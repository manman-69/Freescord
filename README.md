# 💬 Freescord - Serveur et Client de Messagerie TCP

Un projet de programmation système et réseau en C implémentant un serveur de discussion multi-utilisateurs et son client, fonctionnant via des sockets TCP.

## 🚀 Fonctionnalités
- **Architecture Multi-threads :** Chaque client connecté est géré par son propre thread pour ne pas bloquer le serveur.
- **Gestion des I/O non-bloquantes :** Utilisation de `poll()` côté client pour permettre l'écriture et la réception simultanée de messages.
- **Buffers optimisés :** Implémentation d'un système de buffer circulaire pour une lecture optimisée des messages sans surcharger les appels systèmes `read()`.
- **Commandes personnalisées :**
  - `/list` : Affiche la liste des utilisateurs actuellement connectés au chat.
  - `/msg [pseudo] [message]` : Permet d'envoyer un message privé à un utilisateur spécifique.
- **Sécurité :** Utilisation de `snprintf` pour formater les messages et prévenir les failles de type buffer overflow.

## 🛠️ Prérequis et Installation
Le projet utilise un système UNIX/Linux et nécessite `gcc` et la bibliothèque `pthread`.

```bash
# Compiler le serveur et le client
make all
