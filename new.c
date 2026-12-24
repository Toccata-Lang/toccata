#include <string.h>
#include <stdio.h>
#include "new.h"
#include "runtime3.h"
#include "graph.h"

int threadCount = 1;
pthread_t threads[2050];
a64 waiting;
a64 glblAlloced;

// Mutex for thread-safe redex operations
pthread_mutex_t redexMutex;

// Condition variable for signaling when redex is available
pthread_cond_t redexCond;

unsigned nodeCount = 0;
a64 rdxCount;
FILE *dotFile;

// Global heap
#ifdef NON_ATOMIC
static u64* nodeBuff = NULL;
#else
static a64* nodeBuff = NULL;
#endif
a64 buffEnd = 0; // Only need to track the end of the node space.
static u64 buffSize = 0; // Size of the main buffer for bounds checking

// Free list for O(1) pair allocation
__thread Location freeList = EMPTY_FREE_LIST; // Head of the free list (atomic for thread safety)

// Redex stack
__thread Pairs pairs;

// Convert a tag to its string representation
const char* tagStr(Tag tag) {
  switch (tag) {
  case VAL: return "VAL";
  case VAR: return "VAR";
  case SUB: return "SUB";
  case ERA: return "ERA";
  case LAM: return "LAM";
  case APP: return "APP";
  case REF: return "REF";
  case VL1: return "VL1";
  case SUP: return "SUP";
  case DUP: return "DUP";
  case OPX: return "OPX";
  case OPY: return "OPY";
  case I60: return "I60";
  case F60: return "F60";
  case LAZ: return "LAZ";
  default: return "UNKNOWN";
  }
}

// TODO: write a time64() function that returns the time as fast as possible as a u64
u64 time64() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (u64)ts.tv_sec * 1000000000ULL + (u64)ts.tv_nsec;
}

void *boom(char *msg, char *file, int line) {
#ifndef SINGLE_THREAD
  pthread_mutex_lock(&redexMutex);
#endif
  fprintf(stderr, "%s at %s:%d\n", msg, file, line);
  fprintf(dotFile, "}\n");
  fclose(dotFile);
  abort();
}

// abort on invalid reduction
void badrdx(Term neg, Term pos) {
  char msg[200];
  sprintf(msg, "Bad interaction: %s %s\na: %p b: %p\n",
	  tagStr(termTag(neg)), tagStr(termTag(pos)),
	  (void *)neg, (void *)pos);
  BOOM(msg);
}

// Create a new term with given tag, label, and location
Term newTerm(Tag tag, Lab lab, Location loc) {
  if (tag == VAL) {
    BOOM("Can't create VAL's with 'term-new'\n");
  }

  u64 loc_bits = ((u64)loc) & LOC_MASK;
  u64 lab_bits = ((u64)lab) & LAB_MASK;
  u64 tag_bits = ((u64)tag) & TAG_MASK;

  Term r = (loc_bits << (TAG_SIZE + LAB_SIZE)) |
    (lab_bits << TAG_SIZE) |
    tag_bits;

  return r;
}

// Get the tag of a term
Tag termTag(Term term) {
  Tag t = (Tag)(term & TAG_MASK);
  if (t == VL1)
    return VAL;
  else
    return t;
}

// Get the label of a term
Lab termOp(Term term) {
  return (Lab)((term >> TAG_SIZE) & LAB_MASK);
}

Lab termLab(Term term) {
  return termOp(term);
}

char hasLocation(Term tree) {
  if (tree == SUB)
    return 0;
  
  switch(termTag(tree)) {
  case VAL:
  case REF:
  case ERA:
  case I60:
  case F60:
    return 0;
    break;

  default:
    return 1;
    break;
  }
}

// Get the location of a term
Location termLoc(Term term) {
#ifdef SAFETY
  if (!hasLocation(term)) {
    char msg[100];
    snprintf(msg, 95, "term has no location: %s", tagStr(termTag(term))); 
    BOOM(msg);
  }
#endif
  return (Location)(term >> (TAG_SIZE + LAB_SIZE));
}

Location portLoc(u64 n, Term trm) {
#ifdef SAFETY
  if (n != 1 && n != 2) {
    fprintf(stderr, "Error: Invalid port number %lu. Port must be 1 or 2.\n", n);
    BOOM("");
  }
#endif
  return n + termLoc(trm) - 1;
}

void pushRedex(Term neg, Term pos) {
  /*
  fprintf(stderr, "store: ");
  printRawTerm(neg);
  fprintf(stderr, "  ");
  printRawTerm(pos);
  fprintf(stderr, "\n");
  // */
#ifdef SAFETY
  if (neg == 0 && pos == 0)
    // shutdown the threads
    neg = 0;
  else if ((neg != ERA && isPositive(neg)) || (pos != ERA && isNegative(pos))) {
    printTerm("bad neg", neg);
    printTerm("bad pos", pos);
    BOOM("bad redex");
    // } else if (interactions[termTag(neg)][termTag(pos)] == &badrdx) {
    // BOOM("bad redex");
  }
#endif

  pairs.rdxs[pairs.count][0] = neg;
  pairs.rdxs[pairs.count++][1] = pos;
  if (pairs.count >= LOCAL_PAIRS_SIZE) {
    BOOM("too many redexes");
  }
}

// Pop a redex (pair of terms) from the reduction bag
// Returns false if the bag is empty, true otherwise
bool popRedex(Term* neg, Term* pos) {
  if (pairs.count > 0) {
    pairs.count -= 1;
    *neg = pairs.rdxs[pairs.count][0];
    *pos = pairs.rdxs[pairs.count][1];
    return true;
  }
  return false;
}

// Get term at location
Term get(Location loc) {
#ifdef NON_ATOMIC
  Term result = nodeBuff[loc];
#else
  Term result = atomic_load_explicit(&nodeBuff[loc], memory_order_relaxed);
#endif
  return result;
}

// Free a pair by adding it to the free list - O(1)
void freePair(Location loc) {
  #ifdef SAFETY
  atomic_fetch_add_explicit(&glblAlloced, -1, memory_order_relaxed);
#endif

  // Clear the second cell
#ifdef NON_ATOMIC
  nodeBuff[loc + 1] = VOID;
#else
  atomic_store_explicit(&nodeBuff[loc + 1], VOID, memory_order_relaxed);
#endif

  Location currTop;
  do {
    currTop = freeList;
    switch(currTop) {
    case LOCK_FREE_LIST:
      break;

    default:
      // Set up the node to point to the current head
#ifdef NON_ATOMIC
      nodeBuff[loc] = newTerm(ERA, 0xFF, currTop);
#else
      atomic_store_explicit(&nodeBuff[loc], newTerm(ERA, 0xFF, currTop), memory_order_relaxed);
#endif
      freeList = loc;
      break;
    }
  } while (currTop == LOCK_FREE_LIST);
}

// Allocate a pair from the free list - O(1)
// By popping a value from the free stack
Location allocPair(void) {
#ifdef SAFETY
  atomic_fetch_add_explicit(&glblAlloced, 1, memory_order_relaxed);
#endif
  Location loc;
  do {
    loc = freeList;
    switch(loc) {
    case LOCK_FREE_LIST:
      break;

    case EMPTY_FREE_LIST:
      loc = atomic_fetch_add_explicit(&buffEnd, 2, memory_order_relaxed);
      // printf("new pair: %d\n", loc);
      // Check if we have space in the buffer
      if (loc >= buffSize) {
	fprintf(stderr, "Error: Not enough space to allocate pair. buffEnd=%u, buffSize=%lu\n",
		loc, buffSize);
	BOOM("");
      }
      break;

    default: {
      // Get the next free pair location
      Term next = get(loc);
      freeList = (Location)(next >> (TAG_SIZE + LAB_SIZE));
    }
      break;
    }
  } while (loc == LOCK_FREE_LIST);
  // printf("alloc: %x\n", loc);
  return (Location)loc;
}

void freeLoc(Location loc) {
#ifdef SAFETY
  Term currVal = get(loc);
  if (currVal == VOID)
    BOOM("double free of odd location");
  else if (termTag(currVal) == ERA && termLab(currVal) == 0xff)
    BOOM("double free of even location");
#endif
#ifdef NON_ATOMIC
  nodeBuff[loc] = VOID;
#else
  atomic_store_explicit(&nodeBuff[loc], VOID, memory_order_relaxed);
#endif
  Location evenLoc = loc & 0xFFFFFFFE;
  if (get(evenLoc) == VOID && get(evenLoc + 1) == VOID) {
    freePair(evenLoc);
  }
}

// Take the term at the given location, replacing it with VOID
// And freeing a VAR chain if needed
// Returns a positive value.
Term take(Location loc) {
  Tag takenTag;
  Term taken;
  do {
    taken = get(loc);
    takenTag = termTag(taken);
    switch(takenTag){
    case SUB:
#ifdef SAFETY
      /*
      if (taken != SUB) {
	char msg[200];
	sprintf(msg, "should never happen! %p", (void *)taken);
	BOOM(msg);
      }
      // */
#endif
    case LAZ:
      break;

    default:
      freeLoc(loc);
      if (takenTag == VAR) {
	loc = termLoc(taken);
      }
    }
  } while (takenTag == VAR);

  switch(takenTag) {
  case SUB:
  case LAZ:
    return newTerm(VAR, 0, loc);

  default:
    return taken;
  }
}

// Atomic swap operation
// If a deferred redex is found, queue it up and return SUB
// Otherwise, return a positive value.
Term swap(Location loc, Term term) {
#ifdef SAFETY
  if (term == VOID)
    BOOM("bad swap");
#endif
#ifdef NON_ATOMIC
  Term result = nodeBuff[loc];
  nodeBuff[loc] = term;
#else
  Term result = atomic_exchange_explicit(&nodeBuff[loc], term, memory_order_relaxed);
#endif
  if (termTag(result) == SUB && result != SUB) {
    Term neg = get(portLoc(1, result));
    Term pos = get(portLoc(2, result));
    pushRedex(neg, pos);
    freePair(termLoc(result));
    result = SUB;
  }
  return result;
}

void forceLazy(Term z) {
  // ⚠️ RACE CONDITION with eraseLazy: forceLazy takes LAZ ports (freeing
  // those locations) but does NOT free the LAZ pair itself. If eraseLazy
  // runs concurrently (via eraVar → swap → eraseLazy), it reads LAZ ports
  // that forceLazy already freed → use-after-free (reads VOID).
  // TODO: freePair(termLoc(z) & 0xFFFFFFFE) after the two take() calls,
  // and add a VOID early-return guard in eraseLazy.
  if (termTag(z) != LAZ)
    return;

  // 'z' is a LAZ term
  Term neg = take(portLoc(1, z));
  Term pos = take(portLoc(2, z));

  if (termTag(neg) == DUP) {
    Location negLoc = termLoc(neg);

    // this is a lazy DUP, which ever port points to itself
    // gets replaced with SUB
    Term curr = get(portLoc(1, neg));
    if (curr == z)
      swap(portLoc(1, neg), SUB);
    curr = get(portLoc(2, neg));
    if (curr == z)
      swap(portLoc(2, neg), SUB);

    if (termTag(pos) == VAR) {
      Location posLoc = termLoc(pos);
      Term lz = swap(posLoc, makePair(SUB, 6, neg, pos));
      if (termTag(lz) == LAZ) {
        forceLazy(lz);
      }
    } else
      pushRedex(neg, pos);
  } else {
    pushRedex(neg, pos);
  }
}

// Move a positive term into a negative location
// If anything besides a deferred redex is there, it must be a
// negative and should be reduced with 'pos'
void move(Location negLoc, Term pos) {
  Term neg = swap(negLoc, pos);
  Tag negTag = termTag(neg);

#ifdef SAFETY
  if (pos != ERA && isNegative(pos)) {
    char s[50];
    sprintf(s,"trying to move a negative to location %.3x: %p", negLoc, (void *)neg);
    BOOM(s);
  }
  if (neg != ERA && isPositive(neg)) {
    char s[50];
    printTerm("moved pos", pos);
    printTerm("pos at neg", neg);
    sprintf(s,"found positive at move target %.3x: %p", negLoc, (void *)neg);
    BOOM(s);
  }
#endif
  if (negTag != SUB) {
    freeLoc(negLoc);
    if (pos == ERA || neg == ERA)
      interact(neg, pos);
    else 
      pushRedex(neg, pos);
  }
}

void moveDuped(Location neg_loc, Term pos) {
  Term neg = get(neg_loc);
  Tag negTag = termTag(neg);
  switch (negTag) {
  case SUB:
    swap(neg_loc, pos);
    break;
    
  case APP:
  case ERA:
  case DUP:
  case OPX:
  case OPY:
    take(neg_loc);
    pushRedex(neg, pos);
    break;

  default: {
    printTerm("moveDuped neg", neg);
    printTerm("moveDuped pos", pos);
    pb();
    char s[50];
    sprintf(s, "unhandled kind of lazy %s", tagStr(negTag));
    BOOM(s);
  }
    break;
  }
}

// Check if a term is positive
bool isPositive(Term term) {
  switch (termTag(term)) {
  case VAL:
  case VL1:
  case VAR:
  case ERA:
  case LAM:
  case REF:
  case SUP:
  case I60:
  case F60:
  case LAZ:
    return true;
  default:
    return false;
  }
}

// Check if a term is negative
bool isNegative(Term term) {
  switch (termTag(term)) {
  case SUB:
  case ERA:
  case APP:
  case DUP:
  case OPX:
  case OPY:
    return true;
  default:
    return false;
  }
}

// Create a new pair with given tag, label, and terms
Term makePair(Tag tag, Lab lab, Term fst, Term snd) {
#ifdef SAFETY
  // Check port polarities based on pair type
  switch (tag) {
  case SUB:
    if (lab == 0)
      BOOM("Invalid SUB pair creation");
    
  case LAM:
  case LAZ:
    // Port 1 must be negative
    if (!isNegative(fst)) {
      fprintf(stderr, "Error: %s pair requires negative term in port 1\n", tagStr(tag));
      fprintf(stderr, "  Port 1 term tag: %s\n", tagStr(termTag(snd)));
      BOOM("");
    }
    // Port 2 must be positive
    if (!isPositive(snd)) {
      fprintf(stderr, "Error: %s pair requires positive term in port 2\n", tagStr(tag));
      fprintf(stderr, "  Port 2 term tag: %s\n", tagStr(termTag(snd)));
      BOOM("");
    }
    break;

  case OPX:
  case OPY:
  case APP:
    // Port 1 must be positive
    if (!isPositive(fst)) {
      fprintf(stderr, "Error: %s pair requires positive term in port 1\n", tagStr(tag));
      fprintf(stderr, "  Port 1 term tag: %s\n", tagStr(termTag(snd)));
      BOOM("");
    }
    // Port 2 must be negative
    if (!isNegative(snd)) {
      fprintf(stderr, "Error: %s pair requires negative term in port 2\n", tagStr(tag));
      fprintf(stderr, "  Port 2 term tag: %s\n", tagStr(termTag(snd)));
      BOOM("");
    }
    break;

  case DUP:
    // Port 1 must be negative
    if (!isNegative(fst)) {
      fprintf(stderr, "Error: %s pair requires negative term in port 1\n", tagStr(tag));
      fprintf(stderr, "  Port 1 term tag: %s\n", tagStr(termTag(snd)));
      BOOM("");
    }
    // Port 2 must be negative
    if (!isNegative(snd)) {
      fprintf(stderr, "Error: %s pair requires negative term in port 2\n", tagStr(tag));
      fprintf(stderr, "  Port 2 term tag: %s\n", tagStr(termTag(snd)));
      BOOM("");
    }
    break;

  case SUP:
    // Port 1 must be positive
    if (!isPositive(fst)) {
      fprintf(stderr, "Error: %s pair requires positive term in port 1\n", tagStr(tag));
      fprintf(stderr, "  Port 1 term tag: %s\n", tagStr(termTag(snd)));
      BOOM("");
    }
    // Port 2 must be positive
    if (!isPositive(snd)) {
      fprintf(stderr, "Error: %s pair requires positive term in port 2\n", tagStr(tag));
      fprintf(stderr, "  Port 2 term tag: %s\n", tagStr(termTag(snd)));
      BOOM("");
    }
    break;

  default:
    fprintf(stderr, "Error: makePair called with invalid tag: %s (%d)\n",
	    tagStr(tag), tag);
    BOOM("");
  }
#endif

  // Get a pair from the free list or by extending buffEnd
  Location loc = allocPair();

#ifdef SAFETY
  if (loc & 0x1)
    BOOM("Bad allocPair return");
#endif

  // Store terms in their respective ports
#ifdef NON_ATOMIC
  nodeBuff[loc] = fst;
  nodeBuff[loc + 1] = snd;
#else
  atomic_store_explicit(&nodeBuff[loc], fst, memory_order_relaxed);
  atomic_store_explicit(&nodeBuff[loc + 1], snd, memory_order_relaxed);
#endif

  Term newPair = newTerm(tag, lab, loc);
  return newPair;
}

// Create a REF term with a specific interaction function
Term ref_make(interactionFn fn) {
  // Store the function pointer in the term, with the REF tag
  return ((Term)fn & ~0xF) | REF;
}

// Utilities
i64 u64_to_i64(u64 u) { return *(i64*)&u; }
// f64 u64_to_f64(u64 u) { return *(f64*)&u; }
u64 i64_to_u64(i64 i) { return *(u64*)&i; }
// u64 f64_to_u64(f64 f) { return *(u64*)&f; }

// These macros build all the different casts to make the operations work
// There's a ton of repetitive copy and paste code
#define CASES_u64(a, b)				\
  case OP_MOD: val = a %  b; break;		\
  case OP_AND: val = a &  b; break;		\
  case OP_OR : val = a |  b; break;		\
  case OP_XOR: val = a ^  b; break;		\
  case OP_LSH: val = a << b; break;		\
  case OP_RSH: val = a >> b; break;
#define CASES_i64(a, b) CASES_u64(a, b)
#define CASES_f64(a, b)

#define PERFORM_OP(x, y, op, type)		\
  {						\
    type val;					\
    type a = u64_to_##type(x);			\
    type b = u64_to_##type(y);			\
    switch (op) {				\
    case OP_ADD: val = a +  b; break;		\
    case OP_SUB: val = a -  b; break;		\
    case OP_MUL: val = a *  b; break;		\
    case OP_DIV: val = a /  b; break;		\
    case OP_EQ : val = a == b; break;		\
    case OP_NE : val = a != b; break;		\
    case OP_LT : val = a <  b; break;		\
    case OP_GT : val = a >  b; break;		\
    case OP_LTE: val = a <= b; break;		\
    case OP_GTE: val = a >= b; break;		\
      CASES_##type(a, b)			\
	}					\
    res = type##_to_u64(val);			\
  }

Term argsNet(NativeArgs *args) {
  Term tail;
  if(args->count < 1)
    BOOM("argsNet");
  else
    tail = args->args[args->count - 1];

  for (int i = args->count - 2; i >= 0; i--) {
    tail = makePair(APP, 0, args->args[i], tail);
  }

  return tail;
}

void varArg(Term trm, Term ref, Term args, NativeArgs *argsStruct) {
  Location trmLoc = termLoc(trm);

  Term val = get(trmLoc);
  switch(termTag(val)) {
  case LAZ:
    swap(trmLoc, SUB);
    forceLazy(val);
	
  case SUB:
    // add the remaining args to argsStruct
    argsStruct->args[argsStruct->count++] = args;

    // create a chain of APP terms from argsStruct
    Term newArgs = argsNet(argsStruct);

    // put 'trm' back in it's place
    swap(portLoc(1, args), trm);

    // make a deferred redex to retry the APP/REF pair when the value becomes available
    Term retry = makePair(SUB, 5, newArgs, ref);

    // and put it in the location 'trm' points to
    Term newArg = swap(trmLoc, retry);
    if (newArg != SUB) {
      // someone slipped the needed trm in since we last looked
      swap(trmLoc, newArg);
      freePair(termLoc(retry));

      // so retry the original APP/REF redex
      pushRedex(newArgs, ref);
    }
    break;

  default:
    printRawTerm(val);
    printf("\n");
    BOOM("nativeArgs");
    break;
  }
}

#ifdef SAFETY
Term termVal(Term val) {
  // ensure a Term is a valid native value
  unsigned type = ((Value *)val)->type;
  if (val & VAL_MASK) {
    fprintf(stderr, "HVM error in %s at line: %d\n", __FILE__, __LINE__);
    fprintf(stderr, "val: %p\n", (void *)val);
    BOOM("");
  }
  return val;
}
#endif

void fcOutsideLocs(Location L, Vector *out);
Term wrapLam(Term lam) {
  TermVal *tv = malloc_term();
  tv->trmLoc = allocPair();
  swap(tv->trmLoc, lam);
  fcOutsideLocs(tv->trmLoc, &tv->closures);
  return (Term)tv;
}

// extract the requested number of native args. I60, F60, REF or VAL terms
Term strictArgs(Term ref, Term args, int expected, NativeArgs *argsStruct) {
  /*
  char *refName = NULL;
  for (unsigned i = 0; i < refsCount; i++) {
    if (refNames[i].fn == (interactionFn)(ref & ~TAG_MASK)) {
      refName = refNames[i].name;
      break;
    }
  }
  if (expected == 1) {
    if (refName != NULL) {
      char msg[200];
      sprintf(msg, "%s %03x:", refName, termLoc(args));
      graphDown(msg, args);
    } else {
      graphDown("unknown", args);
    }
    // if (strcmp(refName, "str-eq") == 0) {
    // print_term("str-eq args", args);
    // }
  }
  // */
  Location resultLoc = portLoc(2, args);
  Tag argsTag = termTag(args);
  if (argsTag == APP || argsTag == OPY) {
    // if 'args' is an APP term
    Location argLoc = portLoc(1, args);
    Term arg = take(argLoc);
    if (expected == 0) {
      return args;
    }

    // 'arg' will only ever be a positive term
    Tag argTag = termTag(arg);
    switch(argTag) {
      // the strict arg types
    case VAL:
    case I60:
    case F60:
    case REF:
      // add it to argsStruct
      argsStruct->args[argsStruct->count++] = arg;
      if (expected > 1)
	// need to get more strict args
	return strictArgs(ref, take(resultLoc), expected - 1, argsStruct);
      else
	return args;
      break;

    case LAM: {
      // add it to argsStruct
      argsStruct->args[argsStruct->count++] = wrapLam(arg);
      if (expected > 1)
	// need to get more strict args
	return strictArgs(ref, take(resultLoc), expected - 1, argsStruct);
      else
	return args;
    }
      break;

    case ERA:
      move(resultLoc, ERA);
      for (int i = 0; i < argsStruct->count; i++)
	dec_and_free(argsStruct->args[i], 1);
      break;

    case SUP:
      for(int i = 0; i < argsStruct->count; i++)
	incRef(argsStruct->args[i], 1);
      Term s1 = take(portLoc(1, arg));
      Term s2 = take(portLoc(2, arg));
      Lab supLabel = termLab(arg);
      int argsCount = argsStruct->count;
      argsStruct->count += 1;

      Term tail1 = makePair(APP, 0, s1, SUB);
      Location tailLoc1 = portLoc(2, tail1);
      argsStruct->args[argsCount] = tail1;
      swap(tailLoc1, makePair(LAZ, 0, argsNet(argsStruct), ref));

      Term tail2 = makePair(APP, 0, s2, SUB);
      Location tailLoc2 = portLoc(2, tail2);
      argsStruct->args[argsCount] = tail2;
      swap(tailLoc2, makePair(LAZ, 0, argsNet(argsStruct), ref));

      Term newSup = makePair(SUP, supLabel,
			      newTerm(VAR, 0, tailLoc1),
			      newTerm(VAR, 0, tailLoc2));
      move(resultLoc, newSup);
      break;

    case VAR:
      varArg(arg, ref, args, argsStruct);
      break;

    case LAZ:
    default: {
      char msg[100];
      sprintf(msg, "unhandled tag %s (0x%x) line: %d\n", tagStr(termTag(arg)),
	     termTag(arg), __LINE__);
      BOOM(msg);
    }
      break;
    }
    argsStruct->count = -1;
    return 0;
  } else {
    // not using BOOM because I want to use printTerm
    fprintf(stderr, "strictArgs expected: %d\n", expected);
    printTerm("strictArgs args", args);
    fprintf(stderr, "unhandled tag %s (0x%x) %p line: %d\n",
	   tagStr(argsTag), argsTag, (void *)args, __LINE__);
    fprintf(dotFile, "}\n");
    fclose(dotFile);
    BOOM("");
    return 0;
  }
}

// ERA/leaf interaction - eraser consumes any leaf term
void eraLeaf(Term neg, Term pos) {
  // Both sides are leaf terms — nothing to do, both are already freed by swap/interact
}

// ERA/LAM interaction: ERA connects to LAM principal
// After: ERA → port1, ERA → port2, body is erased
void eraLam(Term neg, Term pos) {
  Term body = take(portLoc(2, pos));
  interact(ERA, body);
  move(portLoc(1, pos), ERA);
}

// APP/LAM interaction - beta reduction
void appLam(Term neg, Term pos) {
  // Take APP's port 1 (positive argument)
  Term arg = take(portLoc(1, neg));

  // Take LAM's port 2 (positive body)
  Term body = take(portLoc(2, pos));

  // Move body to APP's port 2 location (negative)
  move(portLoc(2, neg), body);

  // Move argument to LAM's port 1 location (negative)
  move(portLoc(1, pos), arg);
}

// Helper: erase a body term, handling ERA specially to avoid interact(ERA, ERA)
static void eraseBody(Term body) {
  if (termTag(body) == ERA) {
    return;
  }
  interact(ERA, body);
}

// ERA interaction for negative triangle nodes (APP, OPX, OPY)
// All have port structure {+ -}, same behavior: port1→ERA, port2→ERA
void negERA(Term neg, Term pos) {
  // get the other possible redex queued up
  move(portLoc(2, neg), ERA);
  // before freeing the entire tree at 'neg'
  interact(ERA, take(portLoc(1, neg)));
}

// SUB/ERA interaction - circle node connects to ERA
// SUB has {- +} polarities — different from APP/OPX/OPY
void subERA(Term neg, Term pos) {
  // neg = SUB, pos = ERA
  // SUB: port1=negative, port2=positive
  if (neg != SUB) {
    // get the other possible redex queued up
    move(portLoc(1, neg), ERA);
    // before freeing the entire tree at 'neg'
    interact(ERA, take(portLoc(2, neg)));
  }
}

// ERA/SUP interaction: ERA connects to SUP principal
// After: two ERAs connect to SUP's ports (x and y erased)
void eraSup(Term neg, Term pos) {
  interact(ERA, newTerm(VAR, 0, portLoc(1, pos)));
  interact(ERA, newTerm(VAR, 0, portLoc(2, pos)));
}

void eraVal(Term neg, Term pos) {
  dec_and_free(pos, 1);
}

void dupLeaf(Term neg, Term pos) {
  if (termTag(pos) == VAL)
    incRef(pos, 1);
  move(portLoc(1, neg), pos);
  move(portLoc(2, neg), pos);
}

// OPX/NUM interaction: OPX principal connects to I60 (#)
// After: # connects to OPY, OPY ports wired: port1=#, port2=b, principal=a
void opyNum(Term neg, Term pos);
void opxNum(Term neg, Term pos) {
  Term arg = swap(portLoc(1, neg), pos);
  Lab op = termOp(neg);
  switch (termTag(arg)) {
  case I60:
    opyNum(newTerm(OPY, op, portLoc(1, neg)), arg);
    break;

  case VAR:
    interact(newTerm(OPY, op, portLoc(1, neg)), arg);
    break;

  default:
    pushRedex(newTerm(OPY, op, portLoc(1, neg)), arg);
  }
  return;
}

// OPY/NUM interaction: OPY principal connects to I60 (#)
// After: b connects to result (#1 op #2)
void opyNum(Term neg, Term pos) {
  NativeArgs arityArgs = {0, {}};
  neg = strictArgs(pos, neg, 1, &arityArgs);
  if (arityArgs.count != 1) {
    return;
  }

  Term x = arityArgs.args[0];
  Tag yType = termTag(pos);
  Location ret = portLoc(2, neg);
  u64 res;
  Lab op = termOp(neg);

#ifdef SAFETY
  switch (termTag(x)) {
  case I60:
  case F60:
    break;

  default: {
    char msg[200];
    sprintf(msg, "wrong value to OPY: %s", tagStr(termTag(x))); 
    BOOM(msg);
  }
    break;
  }
#endif

  switch (yType) {
  case I60: PERFORM_OP(getU64(x), getU64(pos), op, i64); break;
    // case F60: PERFORM_OP(x, y, op, f64); break;
  }

  Term result = newNum(yType, res);
  // If old value is ERA, swap would erase the result.
  // Free the pair first, then store result directly.
  Term old = get(ret);
  if (termTag(old) == ERA) {
    Location evenLoc = ret & 0xFFFFFFFE;
    freePair(evenLoc);  // free pair while ERA is still at ret
    atomic_store_explicit(&nodeBuff[ret], result, memory_order_relaxed);
  } else {
    move(ret, result);
  }
  return;
}

void eraseLazy(Term laz) {
  // peek at the negative port of the LAZ node
  Term negLaz = get(portLoc(1, laz));
  switch (termTag(negLaz)) {
  case DUP: {
#ifndef CHECK_MEM_LEAK
    // this may cause a race condition with forceLazy
    BOOM("Make this threadsafe");
#endif  
    // get the first port of the DUP
    Term origDup1 = swap(portLoc(1, negLaz), SUB);
    if (origDup1 == SUB) {
      // another thread beat us here. Let them handle it.
      break;
    }
    Term posLaz = get(portLoc(2, laz));
    Term origDup2 = swap(portLoc(2, negLaz), SUB);
    Tag t1 = termTag(origDup1);
    Tag t2 = termTag(origDup2);

    if (t1 == ERA && t2 == ERA) {
      BOOM("This is still needed");
      freePair(termLoc(negLaz));
      interact(ERA, posLaz);
    } else if (t1 == LAZ) {
      freeLoc(portLoc(2, negLaz));
      move(portLoc(1, negLaz), posLaz);
    } else if (t2 == LAZ) {
      freeLoc(portLoc(1, negLaz));
      move(portLoc(2, negLaz), posLaz);
    }
    freePair(portLoc(1, laz));
  }
    break;

  case OPX:
  case OPY:
  case APP:
    move(portLoc(1, laz), ERA);
    interact(ERA, take(portLoc(2, laz)));
    break;

  default:
    BOOM("eraseLazy: unhandled kind of lazy");
    break;
  }
}

void eraVar(Term era, Term var) {
  Term val = take(termLoc(var));
  if (termTag(val) == VAR) {
    Term lz = swap(termLoc(val), ERA);
    if (lz != SUB) {
      eraseLazy(lz);
    }
  } else {
    interact(ERA, val);
  }
  return;
}

Term makeLazyDup(Lab lb, Term arg) {
  Term dp = makePair(DUP, lb, SUB, SUB);
  Tag t = termTag(arg);
  if (t == I60 || t == F60 || t == REF || t == VAL) {
    incRef(arg, 1);
    swap(portLoc(1, dp), arg);
    swap(portLoc(2, dp), arg);
  } else {
    Term lz = makePair(LAZ, 0, dp, arg);
    swap(portLoc(1, dp), lz);
    swap(portLoc(2, dp), lz);
  }
  return dp;
}

Term getVar(Term var) {
  if (termTag(var) == VAR)
    return getVar(get(termLoc(var)));
  else
    return var;
}

Term copy(Location cell, Value **visited);

// distribute a negative through a SUP
void negSup(Term neg, Term sup) {
  Term tm1 = take(portLoc(1, sup));
  Term tm2 = take(portLoc(2, sup));
  if (termTag(tm1) == ERA) {
    pushRedex(neg, tm2);
  } else if (termTag(tm2) == ERA) {
    pushRedex(neg, tm1);
  } else {
    Lab supLab = termLab(sup);
    Tag negTag = termTag(neg);
    Lab negLab = termLab(neg);

    char s[100];
    sprintf(s, "orig before %ld", rdxCount);
    subGraph(s, get(portLoc(1, neg)), 0);

    /* no labels
    // make test14.toc pass with this
    Value *visited = (Value *)&emptyBMI;

    Term newT = copy(portLoc(1, neg), &visited);

    dec_and_free((Term)visited, 1);

    Term arg = take(portLoc(1, neg));
    Location ret = portLoc(2, neg);

    Term cn1 = makePair(negTag, negLab, arg, SUB);
    swap(portLoc(2, cn1), makePair(LAZ, 0, cn1, tm1));
    Term cn2 = makePair(negTag, negLab, newT, SUB);
    swap(portLoc(2, cn2), makePair(LAZ, 0, cn2, tm2));
    Term dp2 = makePair(SUP, supLab,
			 newTerm(VAR, 0, portLoc(2, cn1)),
			 newTerm(VAR, 0, portLoc(2, cn2)));
    move(ret, dp2);

    subGraph("orig after", get(portLoc(1, neg)), 0);
    subGraph("copy", newT, 0);
    // */

    //* original
    Term arg = take(portLoc(1, neg));
    Location ret = portLoc(2, neg);
    Term dp1 = makeLazyDup(supLab, arg);
    Term cn1 = makePair(negTag, negLab,
			 newTerm(VAR, 0, portLoc(1, dp1)),
			 SUB);
    Term lz1 = makePair(LAZ, 0, cn1, tm1);
    swap(portLoc(2, cn1), lz1);
    Term cn2 = makePair(negTag, negLab,
			 newTerm(VAR, 0, portLoc(2, dp1)),
			 SUB);
    swap(portLoc(2, cn2), makePair(LAZ, 0, cn2, tm2));
    // TODO: could you make the ports of the SUP store direct LAZ terms
    // and not VAR's?
    Term dp2 = makePair(SUP, supLab,
			 newTerm(VAR, 0, portLoc(2, cn1)),
			 newTerm(VAR, 0, portLoc(2, cn2)));
    move(ret, dp2);
    // */
  }
}

void dupLam(Term dup, Term lam) {
  if (get(portLoc(1, dup)) == ERA) {
    take(portLoc(1, dup));
    move(portLoc(2, dup), lam);
  } else if (get(portLoc(2, dup)) == ERA) {
    take(portLoc(2, dup));
    move(portLoc(1, dup), lam);
  } else {
    Term duped = wrapLam(lam);
    incRef(duped, 1);
    move(portLoc(1, dup), duped);
    move(portLoc(2, dup), duped);
  }
  return;
}

// Duplication-Superposition interaction
// DUP connects to SUP. Two variants:
// - Same label: annihilation — aux ports rewired, both nodes consumed
// - Different labels: commutation/expansion — new SUP + LAZ/DUP chains
void dupSup(Term dup, Term sup) {
  Lab dupLab = termLab(dup);
  Lab supLab = termLab(sup);

  if (dupLab == supLab) {
    // BOOM("Yep, still happens");
    // Annihilation: both nodes consumed
    // Take SUP's aux ports
    Term s1 = take(portLoc(1, sup));
    Term s2 = take(portLoc(2, sup));

    // move to DUP's ports
    move(portLoc(1, dup), s1);
    move(portLoc(2, dup), s2);
  } else {
    // Different labels: check for ERA in DUP ports
    Term dp1 = get(portLoc(1, dup));
    Term dp2 = get(portLoc(2, dup));

    if (dp1 == ERA) {
      take(portLoc(1, dup));
      move(portLoc(2, dup), sup);
    } else if (dp2 == ERA) {
      take(portLoc(2, dup));
      move(portLoc(1, dup), sup);
    } else {
      // Expansion: take SUP aux ports
      Term x = take(portLoc(1, sup));
      Term y = take(portLoc(2, sup));
      Tag xVar = termTag(x) == VAR;
      Tag yVar = termTag(y) == VAR;

      if (xVar && termLoc(x) == portLoc(1, dup)) {
	freeLoc(portLoc(1, dup));
	move(portLoc(2, dup), y);
      } else if (xVar && termLoc(x) == portLoc(2, dup)) {
	freeLoc(portLoc(2, dup));
	move(portLoc(1, dup), y);
      } else if (yVar && termLoc(y) == portLoc(1, dup)) {
	freeLoc(portLoc(1, dup));
	move(portLoc(2, dup), x);
      } else if (yVar && termLoc(y) == portLoc(2, dup)) {
	freeLoc(portLoc(2, dup));
	move(portLoc(1, dup), x);
      } else {
	// x,y → new DUP nodes (lazy DUP chains)
	Term dup1 = makeLazyDup(dupLab, x);
	Term dup2 = makeLazyDup(dupLab, y);

	// Two new SUP nodes: each connects to both DUP chains
	Term sup1 = makePair(SUP, supLab,
			     newTerm(VAR, 0, portLoc(1, dup1)),
			     newTerm(VAR, 0, portLoc(1, dup2)));
	Term sup2 = makePair(SUP, supLab,
			     newTerm(VAR, 0, portLoc(2, dup1)),
			     newTerm(VAR, 0, portLoc(2, dup2)));

	// Wire DUP aux ports to new SUPs
	move(portLoc(1, dup), sup1);
	move(portLoc(2, dup), sup2);
      }
    }
  }
  return;
}

// Application-Value interaction
long unsigned dupLabel = 0;

unsigned newDupLabel() {
  if (dupLabel < minDupLabel)
    dupLabel = minDupLabel;

  return dupLabel++;
}

static void fcStore(Location loc, Term term) {
#ifdef NON_ATOMIC
  nodeBuff[loc] = term;
#else
  atomic_store_explicit(&nodeBuff[loc], term, memory_order_relaxed);
#endif
}

// The visited set for the fcOutside* walk: a scratch HAMT (runtime3's
// hash-map) keyed by the pair's Location boxed as I60, with the key stored
// as its own value (set semantics).  I60 terms are refcount-free, so the
// HAMT's refcounting is a no-op for our keys and values and only the node
// refs need balancing (the root holds one ref at all times).  The root is
// owned by fcOutsideLocs, which creates it (from the static emptyBMI) and
// frees it when the walk ends; the walk functions thread it through as a
// parameter because fcVisitedAdd may replace it with a freshly allocated
// node.  Unlike the old full-heap fcMap array, this is rebuilt per
// fcOutsideLocs call and freed afterwards (nodes go back to the per-thread
// recycling pools).

static Value *fcVisitedAdd(Value *root, Term key, Term val) {
  // mutateAssoc consumes one ref on 'root' and returns the (possibly new)
  // root holding one ref; integerSha1 is the same hasher getHashVal uses
  // for I60 keys, so internal hash recomputation stays consistent
  return mutateAssoc(root, (Value *)key, (Value *)val, integerSha1(key), 0);
}

static Value *fcVisitedRmv(Value *root, Term key) {
  // mutateAssoc consumes one ref on 'root' and returns the (possibly new)
  // root holding one ref; integerSha1 is the same hasher getHashVal uses
  // for I60 keys, so internal hash recomputation stays consistent
  return baseDissoc(root, (Value *)key, integerSha1(key), 0);
}

// Returns the value mapped to 'key', or 0 if absent.  Stored values are
// always I60 terms (refcount-free), so the found value can be handed back
// as-is; 0 is never a stored value (newI60 of anything carries the I60 tag).
static Term fcVisitedGet(Value *root, Term key) {
  // mapGet consumes one ref each on node, key and def; the node ref is
  // replaced by the incRef above, I60 keys and the static notFound sentinel
  // make their decs no-ops
  Value *found = mapGet((FnArity *)0, (Value *)incRef((Term)root, 1),
		    (Value *)key, notFoundPtr, integerSha1(key), 0);
  if (found == notFoundPtr) {
    return 0;
  }
  return (Term)found;
}

// walk the pair at 'L' (and everything reachable from it), threading the
// visited map's root through and returning the (possibly replaced) root
static Value *fcOutsideVarsLoc(Location L, Vector *out, Value *root);
static Value *fcOutsidePort(Location L, u32 port, Vector *out, Value *root) {
  Term p = get(L + port);

  while (termTag(p) == VAR) {
    Location next = termLoc(p);
    Term val = get(next);
    if (termTag(val) == VAR) {
      p = val;
    } else
      break;
  }
  Tag pTag = termTag(p);

  if (pTag == VAR) {
    // the terminal content lives in the cell the last VAR points at
    Location target = termLoc(p);
    Term content = get(target);
    if (content == SUB) {
      // the VAR points at a hole — outside the network
      // TODO: when termLab is removed, this needs to be adjusted to:
      // mutateVectConj(out, target);
      // but that's not quite right either. Need a tag that won't cause
      // dec_and_free attempt to free it.
      mutateVectConj(out, newI60(target));
    } else if (hasLocation(content)) {
      // the VAR points at a cell holding a pair — that pair is part of
      // the network (reachable through this VAR) — descend into it
      return fcOutsideVarsLoc(termLoc(content), out, root);
    } else {
      // the VAR points at a leaf cell — outside the network
      // TODO: when termLab is removed, this needs to be adjusted to:
      // mutateVectConj(out, target);
      mutateVectConj(out, newI60(target));
    }
  } else if (hasLocation(p)) {
    // a pair: walk it (the visited table guards against cycles)
    return fcOutsideVarsLoc(termLoc(p), out, root);
  } else if (pTag == VAL) {
    if (p == 0 || ((Value *)p)->type != TermType) {
      // not a TermType box (a Vector/String/etc., or the zero value):
      // no sub-network to walk
    } else {
      // a boxed term: walk its sub-network
      TermVal *tv = (TermVal *)p;
      return fcOutsideVarsLoc(tv->trmLoc, out, root);
    }
  }
  return root;
}

static Value *fcOutsideVarsLoc(Location L, Vector *out, Value *root) {
  Term key = newI60(L);
  if (fcVisitedGet(root, key) != 0) {
    return root;
  }
  root = fcVisitedAdd(root, key, key);

  root = fcOutsidePort(L, 0, out, root);
  root = fcOutsidePort(L, 1, out, root);
  return root;
}

void fcOutsideLocs(Location L, Vector *out) {
  // start from a fresh empty map; free it when the walk is done (the
  // static emptyBMI takes the copy path in fcVisitedAdd, never mutated)
  Value *visited = (Value *)&emptyBMI;
  visited = fcOutsideVarsLoc(L, out, visited);
  dec_and_free((Term)visited, 1);
}

// ---- Q7: TermVal box wiring for copy() (docs/copy-suspend.md) -----
// fastCopy keeps needsCopy/boxMemo/fcMap for itself; the new copy folds
// its box memo into the visited HAMT instead (no separate structure).

// fastCopy's needsCopy, re-wired to the visited HAMT: a box must be
// deep-copied when any of its recorded closure targets lies inside the
// current copy set.  (Every copied pair registers both of its cells, so
// a closure Location can be looked up as-is.)
static unsigned copyNeedsCopy(Term p, Value **visited) {
  Vector *vect = &((TermVal *)p)->closures;
  if (vect->count > 0) {
    for (unsigned i = 0; i < vect->count; i++) {
      Location L = getI60(vectGet(vect, i));
      if (fcVisitedGet(*visited, newI60(L)) != 0)
        return 1;
    }
  }
  return 0;
}

// The TermVal box case (fastCopy-invariants section 4): share the box
// as-is unless it closes over something inside the copy set; then
// deep-copy the sub-network and wrap it in one fresh box.  The fresh
// box is memoized in the visited HAMT under its wrapper cell's location,
// so every port referencing this box shares that one fresh wrapper (refs
// == number-of-copy-ports).  The wrapper cell is private to the box (it
// is never part of the copied network and no VAR points at it), so its
// key cannot collide with a pair registration.  The fresh box's closures
// stay empty (malloc_term): the memo entry intercepts every
// re-encounter of the original box before copyNeedsCopy runs, and the
// walk only ever reads original cells, so needsCopy is never consulted
// on a copied box (Q7's closures-re-recording verify point).
static Term copyTermValBox(TermVal *tv, Value **visited) {
  if (!copyNeedsCopy((Term)tv, visited)) {
    // not closing over the copy set: share, with a fresh ref per port
    incRef((Term)tv, 1);
    return (Term)tv;
  }

  // second encounter: fcVisitedGet returns the stored box with +1,
  // which is this port's ref
  Term found = fcVisitedGet(*visited, newI60(tv->trmLoc));
  if (found != 0)
    return found;
  // first encounter: make the fresh box and register it BEFORE the
  // descent, so a nested re-encounter during it (a sub-network capturing
  // this same box) shares this box instead of making a second one over
  // the same sub-network.  The HAMT takes ownership of the incRef'd box
  // and releases it when the map is freed.
  TermVal *tv2 = malloc_term();   // refs = 1 = the first port's ref
  tv2->trmLoc = allocPair();      // fresh wrapper cell, as wrapLam builds it
  *visited = fcVisitedAdd(*visited, newI60(tv->trmLoc), incRef((Term)tv2, 1));
  // deep copy: copy() reads the root handle from the wrapper cell and
  // copies the sub-network; the sub-network's pairs register themselves,
  // de-duping any other route into it.  swap (not fcStore) mirrors how
  // wrapLam fills a fresh box wrapper; the old cell content is free-list
  // or fresh-buffer junk, safe to discard.
  swap(tv2->trmLoc, copy(tv->trmLoc, visited));
  return (Term)tv2;
}

// 'cell' is the cell the source term is read from (an original port cell, or
// the box's trmLoc); 'copy' takes the term from it as its first step.  The
// bare-hole branch uses 'cell' directly: it rewires the chain's last hop
// through the new DUP's port 1, the same claim fcDupCell performs on 'c'.
Term copy(Location cell, Value **visited) {
  Term src = get(cell);

  if (src ==  SUB)
    return src;

  switch(termTag(src)) {
  case ERA:
  case REF:
  case I60:
  case F60:
    return src;

  case VAL:
    // A VAL box is not a pair header -- there is no location to register,
    // so it must be handled before the visited lookup (termLoc would BOOM).
    // A TermType box goes through the Q7 wiring (share unless it closes
    // over the copy set); anything else is a plain value: share with a
    // fresh reference (fastCopy-invariants section 3).
    if (((Value *)src)->type == TermType)
      return copyTermValBox((TermVal *)src, visited);
    else if (src != VOID)
      incRef(src, 1);
    return src;

  default:
    break;
  }

  Location L = termLoc(src);
  Term key = newI60(L);
  Term mapped = fcVisitedGet(*visited, key);
  if (mapped != 0) {
    // already copied: point at the copy's base
    return newTerm(termTag(src), termLab(src), getI60(mapped));
  }

  Tag srcTag = termTag(src);
  switch(srcTag) {
  case LAM:
  case APP:
  case DUP:
  case LAZ:
  case OPX:
  case OPY:
  case SUP: {
    // Same claim-then-recurse as LAM, for the pair shapes that occur
    // inside a captured thunk's sub-network (the argsNet APP spine, the
    // self-referencing lazy-DUP loop), other pairs inside the copied
    // network (SUP, OPX/OPY), and thunks reached directly.
    // Registering before recursing is what makes cycles terminate: a
    // lazy-DUP's ports hold the LAZ header itself, so re-entering through
    // them hits the map and returns a header pointing at the copy -- the
    // self-reference is restored with no special case.
    Location newBase = allocPair();
    *visited = fcVisitedAdd(*visited, key, newI60(newBase));
    *visited = fcVisitedAdd(*visited, newI60(L + 1), newI60(newBase + 1));
    Term leftCopy = copy(L, visited);
    Term rghtCopy = copy(L + 1, visited);
    fcStore(newBase, leftCopy);
    fcStore(newBase + 1, rghtCopy);
    if (srcTag == DUP) {
      if (termTag(leftCopy) == ERA) {
	freePair(newBase);
	*visited = fcVisitedRmv(*visited, key);
	*visited = fcVisitedRmv(*visited, newI60(L + 1));
	return rghtCopy;
      } else if (termTag(rghtCopy) == ERA) {
	freePair(newBase);
	*visited = fcVisitedRmv(*visited, key);
	*visited = fcVisitedRmv(*visited, newI60(L + 1));
	return leftCopy;
      }
    } else if (srcTag == SUP) {
      if ( termTag(leftCopy) == ERA) {
	freePair(newBase);
	*visited = fcVisitedRmv(*visited, key);
	*visited = fcVisitedRmv(*visited, newI60(L + 1));
	return rghtCopy;
      } else if (termTag(rghtCopy) == ERA) {
	freePair(newBase);
	*visited = fcVisitedRmv(*visited, key);
	*visited = fcVisitedRmv(*visited, newI60(L + 1));
	return leftCopy;
      }
    }

    return newTerm(termTag(src), termLab(src), newBase);
  }
    break;

  case VAR: {
    // Follow the indirection chain to the terminal cell -- the cell the
    // last VAR points at -- and its content.  VAR chains are acyclic: a
    // live network has no indirection loops.
    // 'cell' is reassigned on each hop: by the end it is the cell holding
    // the chain's last VAR -- the cell that gets rewired through a fresh DUP
    // when the terminal needs claiming.  It starts at the cell the VAR was
    // read from.
    Location tLoc = termLoc(src);
    Term val = get(tLoc);
    while (termTag(val) == VAR) {
      cell = tLoc;
      tLoc = termLoc(val);
      val = get(tLoc);
    }

    Term hit = fcVisitedGet(*visited, newI60(tLoc));
    if (hit != 0)
      return newTerm(VAR, 0, getI60(hit));

    // A bare hole: the value is not there yet.  Same claim as fcDupCell's
    // bare-SUB path: rewire the chain's last hop through port 1 of a fresh
    // DUP (the original keeps resolving its own share through the link) and
    // plant a deferred redex at the landing cell.  When the filler arrives,
    // swap displaces the retry and queues (d, VAR->tLoc); negVar takes the
    // value and hands it to the DUP, which fills both ports.  The copy's
    // port gets port 2.
    if (val == SUB) {
      Term d = makePair(DUP, newDupLabel(), SUB, SUB);
      Term cur = swap(cell, newTerm(VAR, 0, portLoc(1, d)));
      if (termTag(cur) != VAR) {
        char msg[120];
        sprintf(msg, "copy: hole DUP claim found %s where the chain's last VAR was expected\n", tagStr(termTag(cur)));
        BOOM(msg);
      }
      Term retry = makePair(SUB, 5, d, newTerm(VAR, 0, termLoc(cur)));
      Term displaced = swap(termLoc(cur), retry);
      if (displaced != SUB) {
        // the hole was filled between the trace and the claim: hand the
        // value to the DUP directly instead of leaving the retry behind
        freePair(termLoc(retry));
        interact(d, displaced);
      }
      return newTerm(VAR, 0, portLoc(2, d));
    }

    // Leaves (numbers, ERA/REF) are immutable values: share as-is.
    // A TermVal box is not a leaf: it goes through the Q7 wiring (share
    // unless it closes over the copy set, then deep-copy with a fresh box).
    if (!hasLocation(val)) {
      if (termTag(val) == VAL) {
	if (((Value *)val)->type == TermType)
	  // a captured multi-ref closure
	  return copyTermValBox((TermVal *)val, visited);
	else
	  incRef(val, 1);
      }
      return val;
    }

    // Otherwise the original closes over this location from outside the
    // copied network: claim it with a fresh lazy DUP so the original and
    // every copy get their own share through the link's two ports.
    switch (termTag(val)) {
    case LAZ: {
      // Lazy copy: the terminal is an unforced thunk.  Do NOT force it and
      // do NOT share it through a lazy DUP -- give the copy its own
      // structural copy of the thunk pair (the original network stays
      // untouched, per fastCopy-invariants section 1).  Forcing the copy's
      // thunk reduces the copied body in the copy's own world.
      //
      // NOTE: this is NOT the preferred approach.  Each world reduces its
      // own copy of the body, so N copies mean N reductions.  We will come
      // back and make it reduce the body once no matter how many copies
      // exist (the suspend-at-lazy-DUP design in docs/copy-suspend.md is
      // the starting point for that).
      //
      // Landing cell: the consumer's VAR chain terminates at tLoc, which
      // in the spine shape IS the self-reference slot -- the negative port
      // cell of the APP/OP spine whose content is this LAZ header.  Forcing
      // takes the header out of that cell, which is why appLam's move into
      // the APP's p2 slot finds a hole rather than the header.  So the
      // copy's landing cell must be the copy's spine p2 slot -- the cell
      // registered for tLoc while the spine was copied -- not a fresh cell.
      // Shapes that do not register tLoc fall back to a fresh landing cell
      // holding a fresh header.
      Location P = termLoc(val);
      Term hitP = fcVisitedGet(*visited, newI60(P));
      if (hitP != 0) {
	// the thunk pair was already copied earlier in this walk (e.g.
	// through a lazy-DUP self-reference port): share that copy
	Term land = fcVisitedGet(*visited, newI60(tLoc));
	if (land != 0)
	  return newTerm(VAR, 0, getI60(land));
	Location R = allocPair();
	fcStore(R, newTerm(LAZ, termLab(val), getI60(hitP)));
	*visited = fcVisitedAdd(*visited, newI60(tLoc), newI60(R));
	return newTerm(VAR, 0, R);
      }
      Term lazOp = get(portLoc(1, val));
      if (termTag(lazOp) == DUP) {
	Term dupedVal = get(portLoc(2, val));
	while (termTag(dupedVal) == LAZ) {
	  dupedVal = get(portLoc(2, dupedVal));
	}
	if (termTag(dupedVal) == VAR && !fcVisitedGet(*visited, newI60(termLoc(dupedVal)))) {
	  Location B = allocPair();
	  Term newDup = newTerm(DUP, 0, B);
	  // claim-then-recurse (as in the LAM case): register before copying
	  // the ports so the self-reference (the spine's p2 holding this LAZ
	  // header) remaps into the copy and the cycle terminates
	  Term laz = makePair(LAZ, 0, newDup,
			      swap(cell, newTerm(VAR, 0, B)));
	  fcStore(B, laz);
	  fcStore(B + 1, laz);
	  return newTerm(VAR, 0, B + 1);
	}
      }
      Location B = allocPair();
      // claim-then-recurse (as in the LAM case): register before copying
      // the ports so the self-reference (the spine's p2 holding this LAZ
      // header) remaps into the copy and the cycle terminates
      *visited = fcVisitedAdd(*visited, newI60(P), newI60(B));
      *visited = fcVisitedAdd(*visited, newI60(P + 1), newI60(B + 1));
      fcStore(B, copy(P, visited));
      fcStore(B + 1, copy(P + 1, visited));
      // the spine copy registered the copy's landing slot for tLoc
      Term land = fcVisitedGet(*visited, newI60(tLoc));
      if (land != 0)
	return newTerm(VAR, 0, getI60(land));
      // non-spine shape: fresh landing cell holding a fresh header
      Location R = allocPair();
      fcStore(R, newTerm(LAZ, termLab(val), B));
      *visited = fcVisitedAdd(*visited, newI60(tLoc), newI60(R));
      return newTerm(VAR, 0, R);
    }
      break;
      

    case SUP: {
      return copy(tLoc, visited);
    }
      break;
      
    default: {
      char msg[140];
      sprintf(msg, "copy: VAR closes over a %s node -- DUP injection not implemented\n",
	      tagStr(termTag(val)));
      BOOM(msg);
      return ERA;
    }
    }
  }
    break;

  case SUB:
  default: {
    char msg[100];
    sprintf(msg, "unhandled tag %s (0x%x) line: %d\n", tagStr(termTag(src)),
	    termTag(src), __LINE__);
    BOOM(msg);
    return ERA;
  }
    break;
  }
}

void appVal(Term app, Term val) {
  if (((Value *)val)->type != TermType) {
    char msg[200];
    sprintf(msg, "Invalid APP VAL pair: %d %ld\n", __LINE__, ((Value *)val)->type);
    BOOM(msg);
  }
  TermVal *tv = (TermVal *)val;
  if (tv->refs == 1) {
    Term trm = swap(tv->trmLoc, ERA);
    if (termTag(trm) == VAR)
      trm = take(termLoc(trm));
    interact(app, trm);
  } else {
    // multi-ref closure: this application gets its own structural copy of
    // the whole network; the original stays in tv->trmLoc for the others

    Value *visited = (Value *)&emptyBMI;
    Term newT = copy(tv->trmLoc, &visited);
    dec_and_free((Term)visited, 1);

    interact(app, newT);
  }
  dec_and_free(val, 1);
  return;
}

void appRef(Term app, Term ref) {
  interactionFn fnPtr;
  fnPtr = (interactionFn)(ref & ~0xF);
  fnPtr(ref, app);
}

void negVar(Term neg, Term var) {
  var = take(termLoc(var));
  if (termTag(var) == VAR) {
    Term val = swap(termLoc(var), neg);
    switch(termTag(val)) {
    case SUB:
      break;

    case LAZ: {
      // a LAZ sitting where the value should be is not duped: forceLazy
      // would reduce the LAZ's own redex and leave the DUP waiting
      // unfilled. Needs a structural copy of the LAZ sub-network.
      // BOOM("negVar: DUP of a LAZ value not implemented");
      forceLazy(val);
    }
      break;

    default:
      BOOM("Duping a bad var");
      // this might be the way to do it.
      // but this shouldn't happen
      take(termLoc(var));
      interact(neg, val);
      break;
    }
  } else {
    interact(neg, var);
  }
  return;
}

void dupSub(Term dup, Term sub) {
  if (termLab(dup) == 1) {
    if (termLab(sub) > 0 && termLoc(dup) == termLoc(sub)) {
      BOOM("Found it!!");
      interact(sub, ERA);
    }
  } else {
    printTerm("DUP", dup);
    printTerm("SUB", sub);
    badrdx(dup, sub);
  }
}

void nop(Term app, Term ref) {
}

// interaction jump table - all entries default to badrdx
interactionFn interactions[16][16] = {
  [0 ... 15] = {[0 ... 15] = &badrdx}
};

void interact(Term neg, Term pos) {
  /*
  if (1) {
    if (termTag(neg) != ERA && termTag(pos) != ERA) {
      if (1) {
	if (0) {
	  fprintf(stderr, "%ld: ", graphCount);
	  // printRawTerm(neg);
	  // fprintf(stderr, " - ");
	  // printRawTerm(pos);
	  // fprintf(stderr, "\n");
	  // pb();
	}

	FILE *currDOT = dotFile;
	unsigned currSubG = subGraphs;
	subGraphs = 0;
	char dotName[100];
	sprintf(dotName, "graphs/%04ld-%ld-%ld.dot", graphCount, neg, pos);
	dotFile = fopen(dotName, "w");
	fprintf(dotFile, "graph grammar {\nranksep=0.1\n");
	graph("NEG", neg, 0);
	graph("POS", pos, nodeCount);
	fprintf(dotFile, "}\n");
	fclose(dotFile);
	dotFile = currDOT;
	subGraphs = currSubG;
      }
      graphCount++;
    }
  }
  // if (rdxCount == 1484)
  // BOOM("all done");
  // */

  // if (termLab(pos) == SUP && termLoc(pos) == 0x15a) {
  // printTerm("NEG", neg);
  // printTerm("POS", pos);
  // }
  // if (termLab(neg) == APP && termLoc(pos) == 0x2c) {
  // printTerm("NEG", neg);
  // printTerm("POS", pos);
  // }

#ifdef STATS
  if (termTag(neg) != ERA && termTag(pos) != ERA) {
    atomic_fetch_add_explicit(&rdxCount, 1, memory_order_relaxed);
  }
#endif
  // Gets the rule type.
  interactionFn rule = interactions[termTag(neg)][termTag(pos)];

  // Swaps ports if necessary.
  rule(neg, pos);
  return;
}

// Perform interactions until the redex stack is empty
// Returns the number of interactions performed
void *normalize(void *v) {
  Term neg, pos;

  // Process redexes until the stack is empty
  while (popRedex(&neg, &pos)) {
    // Perform the interaction
    interact(neg, pos);
  }
  /*
  u64 waitingThreads = atomic_load_explicit(&waiting, memory_order_relaxed);
  if (waitingThreads > 0) {
    pthread_mutex_lock(&redexMutex);
    pthread_cond_signal(&redexCon);
    pthread_mutex_unlock(&redexMutex);
  }
  // */

  u64 *res = malloc(sizeof(u64));
  // *res = rdxCount;
  return res;
}

Term makeOp(Lab op, Term x, Term y) {
  Term t = makePair(OPX, op, y, SUB);
  Term ret = newTerm(VAR, 0, portLoc(2, t));
  swap(termLoc(ret), makePair(LAZ, 0, t, x));
  return ret;
}

// For testing/debugging only
void printRawTerm(Term t) {
  if (t == 0) {
    fprintf(stderr, "  FREE   ");
  } else {
    Tag tag = termTag(t);
    Lab lab = termLab(t);
    switch(termTag(t)) {
    case ERA:
    case I60:
    case F60:
      fprintf(stderr, "%s %x", tagStr(tag), lab);
      break;

    case SUB:
      if (lab > 0) {
	fprintf(stderr, "%s %x %.3lx", tagStr(tag), lab, (t >> (TAG_SIZE + LAB_SIZE)));
      } else
	fprintf(stderr, "%s %x", tagStr(tag), lab);
      break;
    case VAL:
      fprintf(stderr, "%s %llx", tagStr(tag), t & ~VAL_MASK);
      break;

    case REF: {
      char *refName = "";
      for (unsigned i = 0; i < refsCount; i++) {
	if (refNames[i].fn == (interactionFn)(t & ~TAG_MASK)) {
	  refName = refNames[i].name;
	  break;
	}
      }
      fprintf(stderr, "%s %llx %s", tagStr(tag), t & ~TAG_MASK, refName);
    }
      break;

      // case REF:
      // printf("REF %s", refName(t));
      // break;

    default:
      fprintf(stderr, "%s %x %.3x", tagStr(tag), lab, termLoc(t));
      break;
    }
  }
}

// Helper to print a term's details
void printTerm(const char* prefix, Term term) {
  fprintf(stderr, "%s:\n", prefix);
  fprintf(stderr, "  Tag: %s (%d, 0x%x)\n", tagStr(termTag(term)), termTag(term), termTag(term));
  Lab lab = termLab(term);
  switch(termTag(term)) {
  case VAL:
  case F60:
    break;

  case ERA:
    fprintf(stderr, "  Label: %.3x\n", termLab(term));
    break;

  case REF:
      fprintf(stderr, "  Fn: %llx\n", term & ~TAG_MASK);
      break;
      
  case I60:
    fprintf(stderr, "  Val: %ld", getI60(term));
    break;

  case VAR:
    fprintf(stderr, "  Location: %.3x\n", termLoc(term));
    // If this is a pair, print its contents
    if (termLoc(term) >= 0) {
      Term first = get(portLoc(1, term));
      fprintf(stderr, "  term: ");
      printRawTerm(first);
      fprintf(stderr, "\n");
    }
    break;

  case SUP:
    if (lab == 1 || lab == 2) {
      fprintf(stderr, "  Location: %.3x\n", termLoc(term));
      fprintf(stderr, "  Label: %.3x\n", lab);
      Term first = get(portLoc(1, term));
      Term second = get(portLoc(2, term));
      fprintf(stderr, "  Refs: %d\n", (int)first);
      fprintf(stderr, "  Second term: ");
      printRawTerm(second);
      fprintf(stderr, "\n");
    } else {
      fprintf(stderr, "  Location: %.3x\n", termLoc(term));
      fprintf(stderr, "  Label: %.3x\n", lab);
      // If this is a pair, print its contents
      if (termLoc(term) >= 0) {
	Term first = get(portLoc(1, term));
	Term second = get(portLoc(2, term));
	fprintf(stderr, "  First term: ");
	printRawTerm(first);
	fprintf(stderr, "\n");
	fprintf(stderr, "  Second term: ");
	printRawTerm(second);
	fprintf(stderr, "\n");
      }
    }
    break;

  case SUB:
    if (lab == 0)
      break;
    
  default:
    fprintf(stderr, "  Location: %.3x\n", termLoc(term));
    fprintf(stderr, "  Label: %.3x\n", lab);
    // If this is a pair, print its contents
    if (termLoc(term) >= 0) {
      Term first = get(portLoc(1, term));
      Term second = get(portLoc(2, term));
      fprintf(stderr, "  First term: ");
      printRawTerm(first);
      fprintf(stderr, "\n");
      fprintf(stderr, "  Second term: ");
      printRawTerm(second);
      fprintf(stderr, "\n");
    }
    break;
  }

  fprintf(stderr, "\n");
}

#ifdef NON_ATOMIC
u64* get_buff(void) {
  return nodeBuff;
}
#else
a64* get_buff(void) {
  return nodeBuff;
}
#endif

void spawn_threads() {
  /*
    long num_cores = 1; // sysconf(_SC_NPROCESSORS_ONLN);, tmp
    if (num_cores < 1) {
    perror("sysconf");
    exit(EXIT_FAILURE);
    }
    // */

  for (long i = 0; i < threadCount; i++) {
    pthread_create(&threads[i], NULL, normalize, (void*)i);
  }
}

// Initialize the virtual machine with a given heap size
void hvmInit(u64 size) {
  srand(time(NULL));

  dotFile = fopen("graphs.dot", "w");
  if (!dotFile) {
    BOOM( "Failed to open graphs.dot\n");
  }
  fprintf(dotFile, "graph grammar {\nranksep=0.1\n");

#ifdef NON_ATOMIC
  nodeBuff = (u64*)calloc(size, sizeof(a64));
#else
  nodeBuff = (a64*)calloc(size, sizeof(a64));
#endif
  if (!nodeBuff) {
    fprintf(stderr, "Failed to allocate memory\n");
    BOOM("");
  }
  buffSize = size;

  interactions[APP][LAM] = &appLam;
  interactions[APP][ERA] = &negERA;
  interactions[OPX][ERA] = &negERA;
  interactions[OPY][ERA] = &negERA;
  interactions[SUB][ERA] = &subERA;
  interactions[ERA][I60] = &eraLeaf;
  interactions[ERA][F60] = &eraLeaf;
  interactions[ERA][LAM] = &eraLam;
  interactions[ERA][SUP] = &eraSup;
  interactions[ERA][VAR] = &eraVar;
  interactions[DUP][I60] = &dupLeaf;
  interactions[OPX][I60] = &opxNum;
  interactions[OPY][I60] = &opyNum;
  interactions[APP][SUP] = &negSup;
  interactions[OPX][SUP] = &negSup;
  interactions[OPY][SUP] = &negSup;
  interactions[DUP][LAM] = &dupLam;
  interactions[DUP][SUP] = &dupSup;
  interactions[DUP][VAL] = &dupLeaf;
  interactions[ERA][VAL] = &eraVal;
  interactions[APP][VAL] = &appVal;
  interactions[DUP][VL1] = &dupLeaf;
  interactions[ERA][VL1] = &eraVal;
  interactions[APP][VL1] = &appVal;
  interactions[APP][REF] = &appRef;
  interactions[APP][VAR] = &negVar;
  interactions[OPX][VAR] = &negVar;
  interactions[OPY][VAR] = &negVar;
  interactions[DUP][VAR] = &negVar;
  interactions[DUP][REF] = &dupLeaf;
  interactions[DUP][SUB] = &dupSub;
  interactions[ERA][REF] = &nop;
  interactions[ERA][ERA] = &nop;

  // Initialize mutex for thread-safe redex operations
  if (pthread_mutex_init(&redexMutex, NULL) != 0) {
    fprintf(stderr, "Failed to initialize mutex\n");
    BOOM("");
  }

  // Initialize condition variable for redex signaling
  if (pthread_cond_init(&redexCond, NULL) != 0) {
    fprintf(stderr, "Failed to initialize condition variable\n");
    BOOM("");
  }
}

// Free allocated memory
void hvmFree(void) {
  if (nodeBuff == NULL) {
    return;
  }

  free(nodeBuff);
  nodeBuff = NULL;

  fprintf(dotFile, "}\n");
  fclose(dotFile);
  dotFile = NULL;
}

void hvmReset(void) {
  if (nodeBuff == NULL || nodeBuff == NULL) {
    fprintf(stderr, "Error: Cannot reset uninitialized VM. Call hvmInit first.\n");
    BOOM("");
  }

  // Clear memory to prevent stale data
  // memset(nodeBuff, 0, buffSize * sizeof(Term));
  memset(nodeBuff, 0, buffSize * sizeof(Term));

  // Reset node index
  atomic_store_explicit(&buffEnd, 0, memory_order_relaxed);;

  // Initialize the free list (initially empty)
  freeList = EMPTY_FREE_LIST;
  atomic_store_explicit(&glblAlloced, 0, memory_order_relaxed);
  atomic_store_explicit(&rdxCount, 0, memory_order_relaxed);
  atomic_store_explicit(&waiting, 0, memory_order_relaxed);
  rdxCount = 0;
}

void checkBuff() {
#ifdef NON_ATOMIC
  u64* buff = get_buff();
#else
  a64* buff = get_buff();
#endif
  if (!buff) {
    printf("nodeBuff is not initialized\n");
    return;
  }
  unsigned leaks = 0;
  for (Location i = 0; i < buffEnd; i += 2) {
    Term t1 = buff[i];
    if (termTag(t1) != ERA || buff[i + 1] != 0) {
      leaks++;
    }
  }
  if (leaks) {
    fprintf(stderr, "\nLeaked pairs!! %u\n", leaks);
    printf("\nLeaked pairs!! %u\n", leaks);
    // pb();
    // pr();
    // BOOM("Leak pairs");
  }
}

// For// Print contents of nodeBuff between start and end locations
void printBuff(Location start, Location end) {
#ifdef NON_ATOMIC
  u64* buff = get_buff();
#else
  a64* buff = get_buff();
#endif
  if (!buff) {
    fprintf(stderr, "nodeBuff is not initialized\n");
    return;
  }
  if (start >= end) {
    fprintf(stderr, "Invalid range: start=%u end=%u\n", start, end);
    return;
  }
  fprintf(stderr, "nodeBuff contents from %u to %u:\n", start, end);
  for (Location i = start; i < end; i += 2) {
    Term t1 = buff[i];
    if ((termLab(t1) != 0xFF) || buff[i + 1] != 0) {
      fprintf(stderr," %.3x  ", i);
      printRawTerm(t1);
      fprintf(stderr,"  ");
      printRawTerm(buff[i + 1]);
      fprintf(stderr,"\n");
    }
  }
  fprintf(stderr, "\n");
}

void pb() {
  printBuff(0, buffEnd);
}

void pr() {
  fprintf(stderr, "Redexes: %d\n", pairs.count);
  for (int i = 0; i < pairs.count; i++) {
    fprintf(stderr, " %.3x  ", i);
    printRawTerm(pairs.rdxs[i][0]);
    fprintf(stderr, "  ");
    printRawTerm(pairs.rdxs[i][1]);
    fprintf(stderr, "\n");
  }
}

// Print the free list for debugging
void printFreeList(void) {
  printf("Free list: ");
  Location ptr = freeList;
  int count = 0;

  if (ptr == EMPTY_FREE_LIST) {
    printf("EMPTY ");
  } else {
    while (ptr != EMPTY_FREE_LIST && count < 100) { // Limit to prevent infinite loops
      printf("%u -> ", ptr);
      Term next = get(ptr);
      if (termTag(next) != ERA) {
        printf("(INVALID: not ERA) ");
        break;
      }
      ptr = (Location)(next >> (TAG_SIZE + LAB_SIZE));
      count++;
    }
  }

  printf("END (count: %d)\n", count);
}
