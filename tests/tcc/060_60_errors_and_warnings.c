void foo (void)
{
  typedef int localfunctype (int);
  extern localfunctype func2;
  typedef void localfunctype (int, int);
}
