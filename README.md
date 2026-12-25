# Orbite 2.0

Jeu de course en portrait pour Sailfish OS. Relie Io à Luna en traversant
douze lunes de 120 m chacune. Les 1 440 m de piste se divisent en 48 tronçons
avec un relais tous les 30 m. Le damier est toujours sûr.

![Menu et trois étapes de la course](apercu-orbite-2.png)

## Choisir une course

Sur l’écran d’accueil, touche les flèches de la première ligne pour changer
de difficulté et celles de la seconde pour sélectionner la course complète
ou une lune d’entraînement. Touche **Départ** pour rouler ou **Commandes**
pour ouvrir le guide.

| Difficulté | Vies | Parcours |
| --- | --- | --- |
| Balade | Illimitées | Vitesse réduite, ponts plus larges, aucun pic et ressorts pour les grands sauts |
| Rallye | 4 au départ | Une vie rendue à chaque changement de lune, jusqu’à quatre. Des sauts manuels dès Triton |
| Expert | 2 au départ | Vitesse accrue, passages étroits, davantage de pics et aucune vie rendue |

En entraînement, les vies sont illimitées quelle que soit la difficulté.
L’arrivée se trouve à la fin de la lune choisie. Seules les courses complètes
comptent pour les records. Chaque difficulté a son propre meilleur temps
dans `records-12`. Le précédent fichier `record` des six lunes reste intact.

## Piloter

- Maintiens un pouce sur la moitié gauche ou droite pour diriger la balle.
  Relâche pour avancer tout droit. La trajectoire reste contrôlable en l’air.
- Pose le deuxième pouce sur l’autre moitié pour sauter. Relève au moins
  un pouce avant le saut suivant.
- Les dalles roses accélèrent, les orange ralentissent et les turquoise
  déclenchent un grand saut. Les dalles jaunes annoncent les pics. Saute
  à deux pouces quand tu arrives dessus.
- Dès Europe, les portails violets permettent de rejoindre la voie du pont
  à la place du turbo. Certains ravins proposent aussi un détour orange.
- Cinq cristaux dorés chargent un bouclier. Au prochain trou ou pic, la
  balle rebondit automatiquement et le bouclier disparaît. Chaque cristal
  ne se ramasse qu’une fois par course, même après une chute.
- Sans bouclier, une chute renvoie au dernier relais. Touche le bouton de
  pause en haut à droite ou réduis le jeu. Choisis ensuite **Reprendre**
  ou **Menu**.

Au clavier, les flèches gauche et droite changent la difficulté, haut et bas
sélectionnent la course, H ouvre le guide et Entrée lance la partie. En jeu,
utilise gauche et droite pour piloter, Espace pour sauter, P pour la pause,
M pour le menu et Échap pour quitter.

## Les douze étapes

Io, Titan, Triton, Europe, Callisto, Ganymède, Encelade, Mimas, Obéron,
Phobos, Charon et Luna. Les six familles de décors combinent volcans,
ports, glaces, flèches cristallines, dunes et éclipses.

![Aperçu des douze lunes](apercu-lunes.png)

## Compilation et tests

Avec le SDK Sailfish OS et une cible aarch64 installée, lance
`sfdk -c target=SailfishOS-5.1.0.11-aarch64 build`. Le RPM se trouve dans
`RPMS/`. Le script `./deploy.sh` compile, installe et lance le jeu sur le
téléphone indiqué par la variable PHONE ou le fichier local .phone.
Le lanceur conserve le confinement Sailjail avec la permission Audio.

Sur un poste avec SDL2 (2.0.18 ou ultérieure), un compilateur C et pkg-config,
`make test` simule les commandes, la pause, les chutes, les boucliers et les
portails. Pour chaque difficulté, le pilote parcourt la course complète,
chaque lune et ses trois reprises aux relais. Il doit arriver sans tomber
ni déclencher de sauvetage. Les aperçus BMP sont produits dans /tmp.
Le script icon.py régénère les icônes avec Pillow.

## Licence

GPL-3.0-or-later. La police, les primitives de dessin et le synthétiseur
proviennent du projet Bitume. Les pistes, les décors et la mélodie sont propres à Orbite.
