#include "stdio-text-protocol/stdio-text-protocol.h"
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint32_t length, overflow;
static command_t command;
void stdio_text_protocol_init(void) { length=0; overflow=0; }
const command_t *stdio_text_protocol_handle(void)
{
    int ch=getchar_timeout_us(0);
    if(ch==PICO_ERROR_TIMEOUT) return NULL;
    if(ch=='\r'||ch=='\n') {
        if(!length&&!overflow) return NULL;
        putchar('\n'); line[length]='\0';
        command=(command_t){0}; command.truncated=overflow!=0;
        char *word=strtok(line," \t");
        command.name=word;
        while((word=strtok(NULL," \t"))!=NULL) {
            if(command.argc<STDIO_TEXT_PROTOCOL_MAX_ARGS) command.argv[command.argc++]=word;
            else command.truncated=true;
        }
        length=0; overflow=0;
        return command.name||command.truncated?&command:NULL;
    }
    if(ch==0x08||ch==0x7f) {
        if(overflow) overflow--; else if(length) length--; else return NULL;
        printf("\b \b"); return NULL;
    }
    if(ch>=32&&ch<=126) {
        if(length+1<sizeof(line)&&!overflow) line[length++]=(char)ch; else overflow++;
        putchar(ch);
    }
    return NULL;
}
