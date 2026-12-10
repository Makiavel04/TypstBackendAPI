# TypstBackendAPI

Gestion des fichiers ouverts au départ.
- Quand init la connection WS, pas de fichier chargé (ou alors le fichier principal)
- Fichier principal a compilé : main.typst, non renomable, non supprimable, ... ou alors une désignation (à mettre en base) ?


Correctifs :
- ajout d'une liste des users d'un projet
- ID pour getFile et revokeAccess ? Normalement connu par client. forcer ./main.typst a id 1 ?


- Import de fichier / png
- Getfile pour des png ? 
- GetHtml / ExportPdf

- req collaborateur
- ower dans info projet
- pour recuperer pdf / html compilé => utiliser ws pour demander si timestamp de derniere demande ou version est < a nouvelle version du serveur
- 