#pragma lib "libplan9.a"
extern "C" {
struct CSmall { char c; };
struct COuter { char c; struct { char d; } in; };
struct CBits { unsigned a : 3; };
}
