
conceptual progress in useless beautiful things

Q: what is the most elegant symbolic representation of reals?

A: idk. but, if we add just one new primitive type to HVM, signs (- and +), plus a midpoint node %{x, y} for (x + y) / 2, we get exact arithmetic on [-1, 1] almost for free. a number is just a tree of midpoints. example:

0 ::= %{-, +}
-1/2 ::= %{-, %{-, +}}
3/4 ::= %{%{%{-, +}, +}, +}

and so on. of course, if we implemented this as a regular ADT, many expressions would represent the same number. to avoid that, we make %{x, y} behave like a computable quotient, i.e., the runtime itself enforces the laws of a midpoint algebra:

%{x, x}
======= idempotence
x

%{x, y}
======= commutativity
%{y, x}

%{%{a, b}, %{c, d}}
=================== mediality
%{%{a, c}, %{b, d}}

this doesn't loop forever because the 3 laws above become 8 oriented interactions. now add the two core interaction: pattern matching on a sign distributes over midpoints, and applying a midpoint of functions distributes over its argument:

λ{-: f; +: g}(%{x, y})
------------------------------------- mat-mid
%{λ{-: f; +: g}(x), λ{-: f; +: g}(y)}

%{f, g}(x)
------------- app-mid
%{f(x), g(x)}

this gives you is the universal property of the free midpoint algebra on {-, +}, natively on HVM5. any function you define on just - and + automatically extends to the unique affine map on the whole interval, and because function spaces inherit midpoints pointwise, currying gives you maps that are affine in each argument, like mul, too.

now the payoff: with that set up, negation and multiplication can be defined as one liners, without recursion:

neg = λ{-: +; +: -}
mul = λ{-: neg; +: λx. x}

neg is just boolean not, and mul is just xnor! both work on arbitrary fractions, because the evaluator pushes them through %{x, y}, and re-normalizes as it goes!

that's beautiful, isn't it?

for non-affine ops, like clamped addition or comparison, we need to look inside a number. so, a match can take a 3rd case, %, which opens the midpoint instead of distributing over it:

λ{-: f; +: g; %: h}(%{x, y})
---------------------------- mat-opn
h(x)(y)

since a number is always in normal form (-, +, %{-, t} or %{t, +}), that is enough to write:

lft = λ{-: -; +: +; %: λx.λy. x}
rgt = λ{-: -; +: +; %: λx.λy. y}
top = λ{-: -; +: +; %: λx.λy. +}
dbl = λ{-: -; +: +; %: λx.λy. %{rgt(x), lft(y)}}
pos = λa. top(lft(a))

dbl(a) is 2a clamped to [-1, 1], and pos(a) is + if a > 0, else -. with those, everything else is still one-liners:

add = λa.λb. dbl(%{a, b})
sub = λa.λb. dbl(%{a, neg(b)})
lt = λa.λb. pos(%{b, neg(a)})
if = λ{-: λt.λf. f; +: λt.λf. t}
min = λa.λb. if(lt(a, b), a, b)

add is "average, then double". lt is "is the average of b and -a positive?".

to be clear: finite trees are the dyadic fractions (k/2^n), not the reals. 1/3 has no finite representation. the reals show up when you allow infinitely nested midpoints. that is Escardó and Simpson's characterization of [-1, 1]: the free iterative midpoint algebra on two points. this is its finite fragment, as a native node. see:

https://cs.bham.ac.uk/~mhe/papers/lics2001-revised.pdf

also, for now, mul is quadratic on the number of digits, but I believe the same trick I mentioned previously would apply here. and, of course, we should get division, logarithm, and all other inverse operations via the trick I also mentioned previously...

...

am I making sense? I don't even know what this point

actually nvm, mat-mid is obviously wrong because it clones f and g, which requires creating a label out of thin air, which is nonsense. it also only save a few bits of neg/mul. the cool part is just the native quotiented Num, which do make all fns much smaller. full code:

also you can get vectors and matrixes for free with just superpositions

Vec ::= Num | %I{x,y}

this is a vector on I axis!

a matrix is a vector on axis I of vectors on axis J

and so on. the same functions above just work

