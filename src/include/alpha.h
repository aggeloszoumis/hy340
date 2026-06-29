#ifndef ALPHA_H
#define ALPHA_H

#include <stdio.h>
#include <stdlib.h>

int yylex(void);
int yyparse(void);
extern FILE* yyin;

struct alpha_token_t {
  unsigned int numline;
  unsigned int numToken;
  char* content;
  char* category;
  char* subcategory;
  char* type;
  struct alpha_token_t* next;
};

struct nested_comment_t {
  unsigned int start_line;
  struct nested_comment_t* next;
};

#define ALPHA_LIBRARY_BUILTINS_COUNT 12
extern const char* alpha_library_builtins[ALPHA_LIBRARY_BUILTINS_COUNT];
int is_builtin_id(const char* id);

#endif