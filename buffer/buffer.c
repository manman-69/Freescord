/*Mohand Manil ZAIDI 12409175
  je déclare qu'il s'agit de mon propre travail.
  Ce travail a été realisé integralement par un humain.*/

#include "buffer.h"
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>


struct buffer {
    int fd;           
    char *data;       
    size_t capacity;  
    size_t count;     
    size_t head;      
    int eof;          
};

buffer *buff_create(int fd, size_t buffsz)
{
    buffer *b = malloc(sizeof(buffer));
    if (!b) return NULL;

    b->fd = fd;
    b->capacity = buffsz;
    b->data = malloc(buffsz);
    b->count = 0;
    b->head = 0;
    b->eof = 0;       

    return b;
}

void buff_free(buffer *b)
{
    if (b) {
        free(b->data);
        free(b);
    }
}

int buff_getc(buffer *b)
{
    if (b->eof && b->head >= b->count) { 
        return EOF;
    }

        if (b->head >= b->count) {
        ssize_t res = read(b->fd, b->data, b->capacity);
        
        if (res <= 0) {
            b->eof = 1;
            return EOF;
        }
        
        b->count = res;
        b->head = 0;   
    }

    return (unsigned char)b->data[b->head++];
}

int buff_ungetc(buffer *b, int c)
{
    if (c == EOF) return EOF;
    
    if (b->head > 0) {
        b->head--;
        b->data[b->head] = c;
        b->eof = 0; 
        return c;
    }
    return EOF;
}

int buff_eof(const buffer *buff)
{
    return buff->eof && (buff->head >= buff->count);
    }

int buff_ready(const buffer *buff)
{
    return buff->head < buff->count;
}

char *buff_fgets(buffer *b, char *dest, size_t size)
{
    if (size <= 1) return NULL;
    
    size_t i = 0;
    while (i < size - 1) {
        int c = buff_getc(b); 
        if (c == EOF) break;
        
        dest[i] = c;
        i++;
        
        if (c == '\n') break; 
    }
    
    if (i == 0) return NULL;     
    dest[i] = '\0'; 
    return dest;
}

char *buff_fgets_crlf(buffer *b, char *dest, size_t size)
{
    if (size <= 1) return NULL;
    
    size_t i = 0;
    while (i < size - 1) {
        int c = buff_getc(b);
        if (c == EOF) break;
        
        dest[i] = c;
        i++;
        
        
        if (c == '\n') {
            if (i >= 2 && dest[i-2] == '\r') {
                break;
            }
        }
    }
    
    if (i == 0) return NULL;
    
    dest[i] = '\0';
    return dest;
}
