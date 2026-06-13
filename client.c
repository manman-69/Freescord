/*Mohand Manil ZAIDI 12409175
  je déclare qu'il s'agit de mon propre travail.
  Ce travail a été realisé integralement par un humain.*/

#include <unistd.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <poll.h>
#include "buffer/buffer.h"
#include "utils.h"
#include <string.h>

#define PORT_FREESCORD 4321

/** se connecter au serveur TCP d'adresse donnée en argument sous forme de
 * chaîne de caractère et au port donné en argument
 * retourne le descripteur de fichier de la socket obtenue ou -1 en cas
 * d'erreur. */
int connect_serveur_tcp(char *adresse, uint16_t port)
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("erreur creation socket client");
        return -1;
    }

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (inet_pton(AF_INET, adresse, &addr.sin_addr) <= 0) {
        perror("erreur inet_pton");
        close(sock);
        return -1;
    }
    
    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("erreur connect");
        close(sock);
        return -1;
    }

    return sock;
}

int main(int argc, char *argv[]) {
    char *adresse_serveur = "127.0.0.1"; 
    if (argc > 1) adresse_serveur = argv[1];

    int sock = connect_serveur_tcp(adresse_serveur, PORT_FREESCORD);
    if (sock < 0) return 1;

    printf("connecté sur le chat \n");

    struct pollfd fds[2];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    fds[1].fd = sock;
    fds[1].events = POLLIN;

   
    buffer *buf_clavier = buff_create(STDIN_FILENO, 512);
    buffer *buf_sock = buff_create(sock, 512);

    char ligne[515]; 

    printf("-authentification-\n");

    
    while (buff_fgets_crlf(buf_sock, ligne, 512) != NULL) {
        crlf_to_lf(ligne);
        if (strcmp(ligne, "\n") == 0) {
            break;
        }
        write(STDOUT_FILENO, ligne, strlen(ligne));
    }

  
    int authentifie = 0;
    while (!authentifie) {
        printf("choisir un pseudo : ");
        fflush(stdout); 
        if (buff_fgets(buf_clavier, ligne, 512) == NULL) break;
        ligne[strcspn(ligne, "\n")] = '\0';

        
        char commande[550];
        snprintf(commande, sizeof(commande), "nickname %s\r\n", ligne);
        write(sock, commande, strlen(commande));

        
        if (buff_fgets_crlf(buf_sock, ligne, 512) != NULL) {
            crlf_to_lf(ligne);
            if (strncmp(ligne, "0 ", 2) == 0) {
                printf("pseudo accepté \n");
                authentifie = 1;
            } else if (strncmp(ligne, "2 ", 2) == 0) {
                printf("refusé : pseudo trop long ou contient un espace\n");
            } else {
                printf("erreur code %s\n", ligne);
            }
        }
    }

    printf("\nvous etes sur le chat\n");
    while (1) {
        
        int timeout = (buff_ready(buf_clavier) || buff_ready(buf_sock)) ? 0 : -1;
        
        int ready = poll(fds, 2, timeout);
        if (ready < 0) {
            perror("Erreur poll");
            break;
        }

      
        if (buff_ready(buf_clavier) || (fds[0].revents & POLLIN)) {
      
            if (buff_fgets(buf_clavier, ligne, 512) != NULL) {
                
                
                lf_to_crlf(ligne);
                
                
                write(sock, ligne, strlen(ligne));
            }
            if (buff_eof(buf_clavier)) {
                break; 
            }
        }

        
        if (buff_ready(buf_sock) || (fds[1].revents & POLLIN)) {
            
            if (buff_fgets_crlf(buf_sock, ligne, 512) != NULL) {
                
               
                crlf_to_lf(ligne);
                
                
                write(STDOUT_FILENO, ligne, strlen(ligne));
            }
            if (buff_eof(buf_sock)) {
                printf("\nconnexion perdue avec le serveur\n");
                break;
            }
        }
    }

    printf("fermeture du client\n");

    buff_free(buf_clavier);
    buff_free(buf_sock);
    close(sock);
    return 0;
}
