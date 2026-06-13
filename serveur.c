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
#include <string.h>
#include "list/list.h"
#include "user.h"
#include "buffer/buffer.h"
#include "utils.h"

#define PORT_FREESCORD 4321


struct list *liste_clients;
int tube[2]; 
pthread_mutex_t mutex_liste = PTHREAD_MUTEX_INITIALIZER; 

void *thread_repeteur(void *arg) {
    char buffer[512];
    ssize_t bytes_read;

    while ((bytes_read = read(tube[0], buffer, sizeof(buffer))) > 0) {
        pthread_mutex_lock(&mutex_liste); 
        
        struct node *curr = liste_clients->first;
        while (curr != NULL) {
            struct user *u = (struct user *)curr->elt;
            write(u->sock, buffer, bytes_read); 
            curr = curr->next;
        }
        
        pthread_mutex_unlock(&mutex_liste);
    }
    return NULL;
}



void *handle_client(void *clt)
{
    struct user *u = (struct user *)clt;
    buffer *buf = buff_create(u->sock, 512); 
    char ligne[512];

   
    char *welcome = "bienvenue sur le serveur Freescord \r\nchoisir un pseudo\r\n\r\n";
    write(u->sock, welcome, strlen(welcome));

    int pseudo_valide = 0;
    while (!pseudo_valide) {
        if (buff_fgets_crlf(buf, ligne, 512) == NULL) break; 
        
        crlf_to_lf(ligne); 
        ligne[strcspn(ligne, "\n")] = '\0'; 

        if (strncmp(ligne, "nickname ", 9) != 0) {
            write(u->sock, "3 \r\n", 4); 
            continue;
        }

        char *pseudo_demande = ligne + 9;
        
        if (strlen(pseudo_demande) > 16 || strchr(pseudo_demande, ' ') != NULL) {
            write(u->sock, "2 \r\n", 4); 
            continue;
        }
        
        strcpy(u->nickname, pseudo_demande);
        write(u->sock, "0 \r\n", 4); 
        pseudo_valide = 1;
    }

   
    if (pseudo_valide) {
        printf("client connecté avec le pseudo : %s\n", u->nickname);

        pthread_mutex_lock(&mutex_liste);
        list_add(liste_clients, u);
        pthread_mutex_unlock(&mutex_liste);

            while (buff_fgets_crlf(buf, ligne, 512) != NULL) {
            crlf_to_lf(ligne);
            
            ligne[strcspn(ligne, "\n")] = '\0'; 
            
          
            if (strcmp(ligne, "/list") == 0) {
                char reponse[512] = "utilisateurs connectés : ";
                
                pthread_mutex_lock(&mutex_liste);
                  struct node *curr = liste_clients->first;
                while (curr != NULL) {
                    struct user *client_connecte = (struct user *)curr->elt;
                    strcat(reponse, client_connecte->nickname);
                    strcat(reponse, " ");
                    curr = curr->next;
                }
                pthread_mutex_unlock(&mutex_liste);
                
                strcat(reponse, "\r\n");
                write(u->sock, reponse, strlen(reponse)); 
            }
            
         
            else if (strncmp(ligne, "/msg ", 5) == 0) {
                char *destinataire = ligne + 5;
                char *message = strchr(destinataire, ' '); 

                if (message != NULL) {
                    *message = '\0'; 
                    message++;       

                    int trouve = 0;
                    pthread_mutex_lock(&mutex_liste);
                    struct node *curr = liste_clients->first;
                    
                    while (curr != NULL) {
                        struct user *cible = (struct user *)curr->elt;
                        if (strcmp(cible->nickname, destinataire) == 0) {
                            char msg_prive[512];
                            snprintf(msg_prive, sizeof(msg_prive), "[privé de %s]> %s\r\n", u->nickname, message);
                            write(cible->sock, msg_prive, strlen(msg_prive));
                            trouve = 1;
                            break;
                        }
                        curr = curr->next;
                    }
                    pthread_mutex_unlock(&mutex_liste);

                    if (!trouve) {
                        char err[512];
                        snprintf(err, sizeof(err), "erreur : utilisateur '%s' introuvable\r\n", destinataire);
                        write(u->sock, err, strlen(err));
                    } else {
                        char conf[512];
                        snprintf(conf, sizeof(conf), "envoyé a [%s]> %s\r\n", destinataire, message);
                        write(u->sock, conf, strlen(conf));
                    }
                } else {
                    write(u->sock, "erreur format : /msg pseudo votre message\r\n", 43);
                }
            }
            
         
            else {
                char message_formate[550]; 
               
                snprintf(message_formate, sizeof(message_formate), "%s> %s\n", u->nickname, ligne);
                lf_to_crlf(message_formate);

                write(tube[1], message_formate, strlen(message_formate));
            }
        }
    }

    printf("client %s déconnecté\n", u->nickname);

    pthread_mutex_lock(&mutex_liste);
    list_remove_element(liste_clients, u);
    pthread_mutex_unlock(&mutex_liste);

    buff_free(buf);
    user_free(u);
    return NULL;
}
int create_listening_sock(uint16_t port) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) return -1;
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) return -1;
    if (listen(sock, SOMAXCONN) < 0) return -1;
    return sock;
}


int main(int argc, char *argv[]) {
    
    liste_clients = list_create();
    if (pipe(tube) == -1) {
        perror("erreur creation tube");
        return 1;
    }


    pthread_t repeteur;
    pthread_create(&repeteur, NULL, thread_repeteur, NULL);
    pthread_detach(repeteur);

    
    int listen_sock = create_listening_sock(PORT_FREESCORD);
    if (listen_sock < 0) return 1;

    printf("serveur Freescord démarré sur le port %d\n", PORT_FREESCORD);

  
    while (1) {
        struct user *u = user_accept(listen_sock);
        if (!u) continue;

        pthread_t thread_client;
        if (pthread_create(&thread_client, NULL, handle_client, u) != 0) {
            user_free(u);
        } else {
            pthread_detach(thread_client);
        }
    }

    close(listen_sock);
    return 0;
}
