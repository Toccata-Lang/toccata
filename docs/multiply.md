
after so many days of no meaningful progress, today something happened!

turns out it is possible to multiply integers in about n*log(n)*log²(n) without FFT on the HVM! the code is embarrassingly small: it just evaluates a polynomial, p(x) = even(x²) + x*odd(x²), where x isn't a number, but a superposition of all the n roots of unity. since x and -x have the same square, the HVM computes each half only once for both, so the n evaluations cost n*log(n), instead of n²

in order for this to work, I'm using a surprisingly convenient encoding of real numbers as a single nested ADT, where the base case is -1 and 1, and each layer adds a dimension (numbers, vectors, matrixes...). not sure yet if it is relevant, but the results are correct, and it is clearly sub-quadratic. I've been trying to do something like that for... my whole life, I guess? I suppose this is the most elegant fast multiplication algorithm I've ever seen, and I'm glad I finally found it

to be clear: there is no FFT in the code at all. turns out FFT is just a way to share the work of evaluating a polynomial at x and -x, which have the same square, and the HVM and its superposition wizardry give you that for free. I (or more like, Fable 🥲) found this almost by accident as I was trying to implement NanoGPT on the HVM

not sure whether that'll be useful for anything but still super cool