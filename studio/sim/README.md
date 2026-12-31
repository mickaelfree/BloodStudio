# Simulateur

Joue un jeu complet sans Roblox. Horloge virtuelle et hasard fixe : même partie, même résultat.

## Un fichier `play/*.play`

```
join Mia                              arrive dans le jeu
touch Mia Coin0                       va toucher un bloc
click Mia Hud.Buy                     clique sur un bouton
wait 5                                laisse passer cinq secondes
leave Mia                             quitte le jeu
expect-stat Mia Coins 1               valeur dans leaderstats
expect-text Mia Hud.Goal 1 / 5 COINS  texte affiché
expect-log Mia wins                   ligne écrite par print
expect-part Coin1                     bloc présent
expect-missing Coin0                  bloc absent
```

Chaque arrivée, contact ou clic prend une seconde. Un contrôle se fait une demi-seconde après.

## Ce qui est simulé

Instances et propriétés courantes, événements, `task`, joueurs, `leaderstats`, interface, RemoteEvents, tweens, tags et DataStore en mémoire.

## Limites

- Pas de physique : rien ne tombe et un contact est demandé par la partie ou vu par l'éditeur.
- Serveur et clients partagent le même processus. Les règles de réplication et de sécurité de Roblox ne sont pas reproduites.
- Une fonction Roblox absente arrête le script avec une erreur, pour ne pas cacher le problème.
- 1 seconde de calcul au plus, 2 Mio de source.

Une partie réussie ici doit encore être essayée une fois dans Roblox Studio avant publication.
