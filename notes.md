# Notes :

## Premiers constats :

 - le solver est la partie qui prend le plus de temps dans le code.
 - la broad phase prend aussi beaucoup de temps

## Premieres idees :

 - Faire une threadpool afin de d'avoir des workers dispo en permanence
 - Paralelliser toutes les phases et faire les transitions de phases quand tous les threads ont fini la phase actuelle
 - Éventuellement mettre du SIMD pour certaines formules (hors scope)


passé en simd reduit les performances, le overhead ne vaut pas le cout.

changer les std::uniqueptr en simples reference augmente de 10% les performances du solver

On peut totalement enlever le calcule de la friction et de la tangente de la boucle pour optimiser encore un peu plus.

Inline la fonction de step du solver donne encore des gains de performance en plus