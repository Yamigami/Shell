#ifndef PARSER_H
#define PARSER_H

char *shell_read_line(void);
char **shell_split_line(char *line);
void shell_free_tokens(char **tokens);

#endif // PARSER_H