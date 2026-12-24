#ifndef SEG_LIBGCC_H
#define SEG_LIBGCC_H

// GCC's soft double arithmetic (libgcc): the EE has no double hardware.

#ifdef __cplusplus
extern "C" {
#endif
double dpadd(double, double);
double dpsub(double a, double b);
double fptodp(float);
double litodp(int x);
int dpcmp(double, double);
int dptoli(double);
unsigned int dptoul(double);
unsigned int fptoui(float x);
#ifdef __cplusplus
}
#endif

#endif // SEG_LIBGCC_H
