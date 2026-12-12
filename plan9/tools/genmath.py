#!/usr/bin/env python3
# Generate the C99 part of APE's math.h and port/mathl.c (long double
# entry points: long double is double on plan9).
import sys

# name, signature pattern with T for the floating type
FUNCS = [
    ("acos", "T(T)"), ("asin", "T(T)"), ("atan", "T(T)"), ("atan2", "T(T, T)"),
    ("cos", "T(T)"), ("sin", "T(T)"), ("tan", "T(T)"),
    ("acosh", "T(T)"), ("asinh", "T(T)"), ("atanh", "T(T)"),
    ("cosh", "T(T)"), ("sinh", "T(T)"), ("tanh", "T(T)"),
    ("exp", "T(T)"), ("exp2", "T(T)"), ("expm1", "T(T)"),
    ("frexp", "T(T, int *)"), ("ilogb", "int(T)"), ("ldexp", "T(T, int)"),
    ("log", "T(T)"), ("log10", "T(T)"), ("log1p", "T(T)"), ("log2", "T(T)"),
    ("logb", "T(T)"), ("modf", "T(T, T *)"),
    ("scalbn", "T(T, int)"), ("scalbln", "T(T, long)"),
    ("cbrt", "T(T)"), ("fabs", "T(T)"), ("hypot", "T(T, T)"),
    ("pow", "T(T, T)"), ("sqrt", "T(T)"),
    ("erf", "T(T)"), ("erfc", "T(T)"), ("lgamma", "T(T)"), ("tgamma", "T(T)"),
    ("ceil", "T(T)"), ("floor", "T(T)"), ("nearbyint", "T(T)"), ("rint", "T(T)"),
    ("lrint", "long(T)"), ("llrint", "long long(T)"),
    ("round", "T(T)"), ("lround", "long(T)"), ("llround", "long long(T)"),
    ("trunc", "T(T)"), ("fmod", "T(T, T)"), ("remainder", "T(T, T)"),
    ("remquo", "T(T, T, int *)"), ("copysign", "T(T, T)"),
    ("nan", "T(const char *)"), ("nextafter", "T(T, T)"),
    ("nexttoward", "T(T, long double)"),
    ("fdim", "T(T, T)"), ("fmax", "T(T, T)"), ("fmin", "T(T, T)"),
    ("fma", "T(T, T, T)"),
]

def split(sig):
    ret, args = sig.split("(", 1)
    return ret, args[:-1].split(", ")

def decl(name, sig, t, suffix):
    ret, args = split(sig)
    ret = t if ret == "T" else ret
    args = [a.replace("T", t) if a.startswith("T") else a for a in args]
    return "extern %s %s%s(%s);" % (ret, name, suffix, ", ".join(args))

def header():
    out = []
    for t, s in (("double", ""), ("float", "f"), ("long double", "l")):
        out.append("/* %s */" % t)
        for n, sig in FUNCS:
            out.append(decl(n, sig, t, s))
    return "\n".join(out)

def mathl():
    out = ["/*", " * The long double functions of C99: long double is double on",
           " * plan9, so each calls its double twin.  Generated.", " */",
           "#include <math.h>", ""]
    for n, sig in FUNCS:
        ret, args = split(sig)
        lret = "long double" if ret == "T" else ret
        params, call = [], []
        for i, a in enumerate(args):
            if a == "T":
                params.append("long double a%d" % i); call.append("a%d" % i)
            elif a == "T *":
                params.append("long double *a%d" % i); call.append("(double*)a%d" % i)
            else:
                params.append("%s a%d" % (a, i)); call.append("a%d" % i)
        out.append("%s\n%sl(%s)\n{\n\treturn %s(%s);\n}\n" % (
            lret, n, ", ".join(params), n, ", ".join(call)))
    return "\n".join(out)

if sys.argv[1] == "h":
    print(header())
else:
    print(mathl())
