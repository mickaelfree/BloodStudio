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

## Une règle du jeu

Sur le serveur, `Evenements.add_rule(function(player, event) return player:GetAttribute("Level") ~= nil end)` : pour qui la réponse est fausse, l'événement n'existe pas encore. Ni compte à rebours, ni ligne dans la liste, ni gain multiplié, ni objet à prendre, ni départ vers le boss. Le serveur le vérifie ; l'attribut `EventHidden_ID` du joueur le dit aux écrans du jeu. La règle est redemandée toutes les cinq secondes, ou tout de suite par `Evenements.refresh(player)`.

Un boss est pour tout le serveur : qui passe devant le voit, mais n'en reçoit rien.

`Evenements.on_start(f)` branché pendant un événement reçoit son début aussitôt.
