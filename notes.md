# Notes :

## Premiers constats :

 - le solver est la partie qui prend le plus de temps dans le code.
 - la broad phase prend aussi beaucoup de temps

## Premieres idees :

 - Faire une threadpool afin de d'avoir des workers dispo en permanence
 - Paralelliser toutes les phases et faire les transitions de phases quand tous les threads ont fini la phase actuelle
 - Éventuellement mettre du SIMD pour certaines formules (hors scope)


Passer en simd reduit les performances, le overhead ne vaut pas le cout.

changer les std::uniqueptr en simples reference augmente de 10% les performances du solver et de la narrow phase.

Broad phase : sortir les conditions de sortie des boucles du corps des boucles pour éviter de les faire pleins de fois par frame.

Pour le solveur :
On peut totalement enlever le calcule de la friction et de la tangente de la boucle pour optimiser encore un peu plus.

Inline la fonction de step du solver donne encore des gains de performance en plus

Trier les contacts par "Couleurs" pour preparer le multithreading.

Implementer le multithreading réduit les temps de calculs de 33% par frame : on passe de 20ms dans le solver à 13ms.

Augmenter la taille des couleurs fait gagner encore quelques ms nous permettant de descendre à 10-11ms (le nombre de threads optimal est de 8).

Pour la broadphase :
On a sorti les conditions de fin de boucle en dehors de la boucle pour éviter de refaire le calcul plusieurs fois inutilement par frame. On a constaté que ces changements avaient peu d'impacts (un peu moins de 1ms gagné au benchmark en monothread).

Pour le multithreaded de la broadPhase, on découpe le total des corps en batchs, chaque batch a son vecteur pour éviter les data races, la narrow phase itère directement sur ces vecteurs pour éviter de les rassembler et de faire des move inutiles.

On a remarqué que certaines opérations était probablement IO bound et que donc il aurait été intéressant d'explorer des solutions asynchrones pour optimiser encore plus.
