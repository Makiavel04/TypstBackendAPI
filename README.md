# TypstBackendAPI

Gestion des fichiers ouverts au départ.
- Quand init la connection WS, pas de fichier chargé (ou alors le fichier principal)
- Fichier principal a compilé : main.typst, non renomable, non supprimable, ... ou alors une désignation (à mettre en base) ?


Correctifs :
- Import de fichier / png

- pour recuperer pdf / html compilé => utiliser ws pour demander si timestamp de derniere demande ou version est < a nouvelle version du serveur
- Pour compil et fichier principale, notifier la room en cas de changement, de renomage, et empecher la suppression du fichier principale.
        -> Classe ou fonction pour maj mainFile en base. Verif des droits au prealable (rename le fait et la fonction pour demander doit verif que owner.)
        -> fonction pour demander a changer le fichier principal : Dans room en passant par id.