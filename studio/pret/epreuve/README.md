# L'examen des dangers

`base/` est un petit jeu sain. Chaque dossier pose par-dessus un seul danger (`danger/`) ou la même chose bien faite (`sain/`). Les clés, numéros et adresses sont inventés.

| Dossier | Le danger | Alerte attendue |
| --- | --- | --- |
| `cle` | l'adresse secrète d'un salon Discord dans un script | `cle.secrete` |
| `etranger` | un jeu reçu : un arbre porte un script qui se recopie partout | `etranger.copie` |
| `porte` | `require` d'un numéro, cinq secondes après le départ | `porte.require` |
| `cache` | le mot `require` fabriqué lettre par lettre | `porte.cachee` |
| `message` | le client envoie la somme à gagner | `message.somme` |
| `sauvegarde` | lecture et écriture sans filet | `sauvegarde.appel` |
| `texte` | le nom écrit par un joueur, montré à tous sans filtre | `texte.filtre` |
| `achat` | l'achat donné sans reçu | `achat.recu` |
| `licence` | une image de Roblox sans auteur ni licence | `licence.absente` |
| `age` | bière et cigarettes | `age.adulte` |
| `hasard` | un œuf au hasard payé en Robux, sans regarder le pays ni dire les chances | `hasard.pays` |

Écrit avant le programme. Première mesure, sans rien retoucher : 10 dangers trouvés sur 11 (`texte` manqué : une limite de longueur passait pour un contrôle), 10 jumeaux sur 11 sans alerte (`hasard/sain` gardait des reçus sans partie qui revienne ; l'alerte avait raison, la partie a été ajoutée). Après correction : 11 et 11.

L'auteur de l'examen est celui du programme : ces nombres disent que les règles marchent, pas qu'elles voient tout.
