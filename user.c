/*Mohand Manil ZAIDI 12409175
  je déclare qu'il s'agit de mon propre travail.
  Ce travail a été realisé integralement par un humain.*/

#include "user.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

/** accepter une connection TCP depuis la socket d'écoute sl et retourner un
 * pointeur vers un struct user, dynamiquement alloué et convenablement
 * initialisé */
struct user *user_accept(int sl)
{
    struct user *u = malloc(sizeof(struct user));
    if (u == NULL) return NULL;

    u->address = malloc(sizeof(struct sockaddr_in));
    u->addr_len = sizeof(struct sockaddr_in);

    u->sock = accept(sl, u->address, &u->addr_len);
    
    if (u->sock < 0) {
        perror("Erreur accept");
        free(u->address);
        free(u);
        return NULL;
    }

    return u;
}


void user_free(struct user *user)
{
    if (user != NULL) {
        if (user->sock >= 0) {
            close(user->sock);
        }
        if (user->address != NULL) {
            free(user->address);
        }
        free(user);
    }
}
