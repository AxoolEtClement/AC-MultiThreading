# Notes :

## Premiers constats :

 - le solver est la partie qui prend le plus de temps dans le code.
 - la broad phase prend aussi beaucoup de temps

## Premieres idees :

 - Faire une threadpool afin de d'avoir des workers dispo en permanence
 - Paralelliser toutes les phases et faire les transitions de phases quand tous les threads ont fini la phase actuelle
 - Éventuellement mettre du SIMD pour certaines formules (hors scope)


passé en simd reduit les performances, le overhead ne vaut pas le cout.

changer les std::uniqueptr en simples reference augmente de 10% les performances du solver et de la narrow phase.

On peut totalement enlever le calcule de la friction et de la tangente de la boucle pour optimiser encore un peu plus.

Inline la fonction de step du solver donne encore des gains de performance en plus

## Idées :

Trier les contacts par "Couleurs" pour preparer le multithreading.

Implementer le multithreading augmente les performances d'environ 50% on passe de 20ms dans le solver à 13ms.

Augmenter la taille des couleurs fait gagner encore quelques ms nous permettant de descendre à 10-11ms (le nombre de threads optimal est de 8).

![img.png](img.png)