#define ZERO_OP         0x00
#define ONE_OP          0x01
#define ALIAS_OP        0x06
#define NAME_OP         0x08

#define SCOPE_OP        0x10
#define BUFFER_OP       0x11
#define PACKAGE_OP      0x12
#define VARPACKAGE_OP   0x13
#define METHOD_OP       0x14

//Prefixes to Values.
#define BYTE_PREFIX     0x0A
#define WORD_PREFIX     0x0B
#define DWORD_PREFIX    0x0C
#define STRING_PREFIX   0x0D
#define QWORD_PREFIX    0x0E

//Arithmetic Operations.
#define ADD_OP          0x72
#define SUBTRACT_OP     0x74 	
#define MULTIPLY_OP     0x77 	
#define DIVIDE_OP       0x78 	
#define MOD_OP          0x85

#define INCREMENT_OP    0x75 
#define DECREMENT_OP    0x76 	

#define LSHIFT_OP       0x79 	
#define RSHIFT_OP       0x7A 	
#define AND_OP          0x7B 	
#define NAND_OP         0x7C 	
#define OR_OP           0x7D 	
#define NOR_OP          0x7E 	
#define XOR_OP          0x7F 	
#define NOT_OP          0x80 	

#define CONCAT_OP       0x73