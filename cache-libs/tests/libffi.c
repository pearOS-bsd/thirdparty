#include <stdio.h>
#include <ffi/ffi.h>
struct s { int a; double b; char c[3]; };
static double f(int a, double b, float c, long long d, struct s e, int g, int h, int i) { return a + b + c + d + e.a + e.b + e.c[2] + g + h + i; }
static void handler(ffi_cif *cif, void *ret, void **args, void *u) { (void)cif; *(ffi_arg *)ret = *(int *)args[0] * *(int *)u; }
int main(void) {
	ffi_type *se[] = { &ffi_type_sint, &ffi_type_double, &ffi_type_schar, &ffi_type_schar, &ffi_type_schar, NULL };
	ffi_type st = { 0, 0, FFI_TYPE_STRUCT, se };
	ffi_type *at[] = { &ffi_type_sint, &ffi_type_double, &ffi_type_float, &ffi_type_sint64, &st, &ffi_type_sint, &ffi_type_sint, &ffi_type_sint };
	int a = 1, g = 6, h = 7, i = 8; double b = 2.5; float c = 3.5f; long long d = 4; struct s e = { 5, 0.25, { 1, 2, 3 } };
	void *av[] = { &a, &b, &c, &d, &e, &g, &h, &i };
	double r = 0; ffi_cif cif;
	printf("prep %d\n", ffi_prep_cif(&cif, FFI_DEFAULT_ABI, 8, &ffi_type_double, at));
	ffi_call(&cif, FFI_FN(f), &r, av);
	printf("call %g struct %zu %d\n", r, st.size, st.alignment);
	void *code; int factor = 11;
	ffi_closure *cl = ffi_closure_alloc(sizeof *cl, &code);
	ffi_cif c2; ffi_type *t2[] = { &ffi_type_sint };
	ffi_prep_cif(&c2, FFI_DEFAULT_ABI, 1, &ffi_type_sint, t2);
	printf("closure %d\n", ffi_prep_closure_loc(cl, &c2, handler, &factor, code));
	printf("result %d\n", ((int (*)(int))code)(6));
	ffi_closure_free(cl);
	return 0;
}
