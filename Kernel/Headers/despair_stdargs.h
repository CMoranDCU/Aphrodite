#define va_start(Variable, Last) __builtin_va_start(Variable, Last)
#define va_end(Variable)	__builtin_va_end(Variable)
#define va_arg(Variable, Last)	__builtin_va_arg(Variable, Last)

typedef __builtin_va_list va_list;
