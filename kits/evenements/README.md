# Kit `evenements`

Des événements à heures fixes, en UTC : gains doublés, objet rare dans le monde ou boss pour tout le serveur, annoncés, avec un compte à rebours et un calendrier. Les réglages sont dans `EvenementsSettings` ; les fonctions du module, en tête de `code/server/Evenements.blood`.

## Avec les écrans du jeu

`Screen: false` dans `EvenementsSettings` : l'écran, les touches et les boutons du kit ne se posent pas. Le reste marche, et rien n'est à éteindre après coup.

| Pour | Chez le joueur |
| --- | --- |
| les événements et leurs heures | `EvenementsHeures.list`, puis `EvenementsHeures.next(event, workspace:GetServerTimeNow())` : début et fin |
| aller au boss | `ReplicatedStorage.EvenementsAller:FireServer(id)` |
| savoir ce qui est gagné | `ReplicatedStorage.EvenementsTaken.OnClientEvent` : Id, vrai, faux ou `"fled"`, gain |
| ce qu'un événement donne, et où en est son boss | attributs `ID` et `Fight_ID` (`"up"`, `"beaten"`) de `EvenementsTaken` |

L'objet déjà trouvé disparaît toujours pour ce joueur.
