# TypstBackendAPI

Gestion des fichiers ouverts au départ.
- Quand init la connection WS, pas de fichier chargé (ou alors le fichier principal)
- Fichier principal a compilé : main.typst, non renomable, non supprimable, ... ou alors une désignation (à mettre en base) ?


Correctifs :
- register en double sur username
- ajout d'une liste des users d'un projet
- logout ?
- ID pour getFile et revokeAccess ? Normalement connu par client. forcer ./main.typst a id 1 ?
- Pour action qui passe par la room, garder necessité de room ouverte ou autorisé ? Instancier room pour action ou passer par ailleur


- Import de fichier / png
- Getfile pour des png ? 
- GetHtml / ExportPdf