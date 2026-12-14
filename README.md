# TypstBackendAPI

Gestion des fichiers ouverts au départ.
- Quand init la connection WS, pas de fichier chargé (ou alors le fichier principal)
- Fichier principal a compilé : main.typst, non renomable, non supprimable, ... ou alors une désignation (à mettre en base) ?


Correctifs :
- Import de fichier / png => si import fichier du meme nom ? Ecrase ou refuse ?

- pour recuperer pdf / html compilé => utiliser ws pour demander si timestamp de derniere demande ou version est < a nouvelle version du serveur

- Plutot qu'un seul patch general, applique un par diff ? => permet de localiser

- Changer le mainfile ? Owner ou droit ecriture ?

- 