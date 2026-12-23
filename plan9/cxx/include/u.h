/*
 * The system's u.h, for C++, where a void* is no other pointer's value.
 */
#include_next <u.h>

#undef nil
#define nil	__null
