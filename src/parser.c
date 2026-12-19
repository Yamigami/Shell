#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * May need to be modified for error handling instead of just exiting the program. 
 */
char *shell_read_line(void)
{
  char *line_buf = NULL;
  size_t line_size = 0;
  ptrdiff_t line_len; 
  line_len = portable_getline(&line_buf, &line_size, stdin);
  if (line_len == -1) {
    if (feof(stdin)) {
      exit(EXIT_SUCCESS);  // EOF found, exit normally
    } else  {
      perror("readline");
      exit(EXIT_FAILURE);
    }
  }
  return line_buf;
}

/* Auxiliary functions - Begin */
/*----------------------------------------------------------------------------------------------*/

static void *xrealloc(void *ptr, size_t new_size) {
  void *new_ptr = realloc(ptr, new_size);
  if (!new_ptr) {
    fprintf(stderr, "shell: allocation error\n");
    free(ptr);  // Free the old pointer to avoid memory leak
    exit(EXIT_FAILURE);
  }
  return new_ptr;
}

static void append_char(char **str, size_t *len, size_t *cap, char ch) {
  if (*len + 1 >= *cap) { // +1 for the null terminator
    *cap = (*cap == 0) ? 16 : (*cap * 2);
    *str = xrealloc(*str, *cap);
  }
  (*str)[(*len)++] = ch;
  (*str)[*len] = '\0';  // Null-terminate the string
}

static char *duplicate_string(const char *src) {
  size_t len = strlen(src);
  char *dest = malloc(len + 1);
  if (!dest) {
    fprintf(stderr, "shell: allocation error\n");
    exit(EXIT_FAILURE);
  }
  strcpy(dest, src);
  return dest;
}

static void push_token(char ***tokens, size_t *num_tokens, size_t *cap_tokens, char *token) {
  if (*num_tokens + 1 >= *cap_tokens) { 
    *cap_tokens = (*cap_tokens == 0) ? 8 : (*cap_tokens * 2);
    *tokens = xrealloc(*tokens, (*cap_tokens) * sizeof(char*));
  }
  (*tokens)[(*num_tokens)++] = token;
  (*tokens)[*num_tokens] = NULL; 
}

/*----------------------------------------------------------------------------------------------*/
/* Auxiliary functions - End */

/*
 * @brief Split a line into tokens (arguments).
 * @param line The input line to split.
 * @return An array of strings (tokens), terminated by a NULL pointer.
 * Note: updated to handle quoted strings and escaped characters. Quoted strings are treated as single tokens, 
 * and escaped characters are included in the token without the backslash.
 */
char **shell_split_line(char *line)
{
  size_t token_array_size = 0, token_array_pos = 0;
  // does not need malloc because it is called with xrealloc afterwards
  char **tokens = NULL;

  size_t temp_buffer_size = 0, temp_buffer_pos = 0;
  // does not need malloc because it is called with xrealloc afterwards
  char *temp_buffer = NULL;

  char quote_char = 0; // 0 means no quote is currently open
  int in_escape = 0; // Flag to indicate if the next character is escaped

  for (size_t i = 0; line[i] != '\0'; i++) {
    char c = line[i];

    if (in_escape) {
      append_char(&temp_buffer, &temp_buffer_pos, &temp_buffer_size, c);
      in_escape = 0;
    } else if (c == '\\') {
      in_escape = 1;
    } else if (quote_char) {
      if (c == quote_char) {
        quote_char = 0; // Close the quote
      } else {
        append_char(&temp_buffer, &temp_buffer_pos, &temp_buffer_size, c);
      }
    } else if (c == '"' || c == '\'') {
      quote_char = c; // Open a new quote
    } else if (c == ' ' || c == '\t' || c == '\n') {
      if (temp_buffer_pos > 0) { // Only push non-empty tokens
        push_token(&tokens, &token_array_pos, &token_array_size, duplicate_string(temp_buffer));
        temp_buffer_pos = 0; // Reset temp buffer position
        temp_buffer[0] = '\0'; // Reset temp buffer to empty string
      }
    } else {
      append_char(&temp_buffer, &temp_buffer_pos, &temp_buffer_size, c);
    }
  }

  if (temp_buffer_pos > 0) { // Push the last token if any
    push_token(&tokens, &token_array_pos, &token_array_size, duplicate_string(temp_buffer));
  }

  if (!tokens) {
    tokens = malloc(sizeof(char*));
    if (!tokens) {
      fprintf(stderr, "shell: allocation error\n");
      exit(EXIT_FAILURE);
    }
    fprintf(stderr, "shell: empty/whitespace only command!\n");
    tokens[0] = NULL;
  }

  if (quote_char) {
    fprintf(stderr, "shell: unmatched quote\n");
  }

  free(temp_buffer);

  return tokens;
}

void shell_free_tokens(char **tokens) {
  if (!tokens) return;

  for (size_t i = 0; tokens[i] != NULL; i++) {
    free(tokens[i]);
  }
  free(tokens);
}