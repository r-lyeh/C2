/* inline definitions, as winnt.h's FORCEINLINE ones: compiled only when called (C99: no external definition) */
void inline_nowhere(void);                       /* defined nowhere */
inline void inline_calls_nowhere(void) { inline_nowhere(); }
__inline int inline_twice(int x) { return 2 * x; }
