# Corrections aux notes du 17 décembre 2026

Relecture du désassemblage de l'OS 1.7.3 et essais dans op1emu.

| Adresse | Note d'origine | Ce que fait le code |
|---|---|---|
| `0x8d4ede64`, `0x8d4edef8`, `0x8d4edf60` | SHIFT+LIFT et DROP | Le slide (shift + encodeur bleu) |
| `0x8c0c2648` → `0x8f00c1a8` → `0x8f00b24c` | non repérée | Le chemin de SHIFT+LIFT |
| `0x8f00aaf0` | lift | Le drop d'une seule piste |
| `0x8f00ac78` | drop, ou bloc interne | Le drop de plusieurs pistes |
| `0x8f00a870` | non repérée | Le drop d'une piste, appelé par les deux précédentes |
| `0x8f00c00c`, `0x8f00c1a8` | do_lift, do_drop | Mise en file d'un lift simple et d'un SHIFT+LIFT |
| `0x84bdd8bc`, `0x84bdd900` | loop_in | Début des deux requêtes de la file des éditions. Les bornes de la boucle sont en `0x84c62220` et `0x84c62224` |

## Plantage de l'ancien essai v19

Le patch visait `0x8f00a9a0`, au milieu de l'instruction de 8 octets qui commence en `0x8f00a99c`. Le processeur signalait donc une instruction indéfinie (exception 33) à cette adresse. De plus, les octets remplacés contenaient un appel relatif, qu'un trampoline ne peut pas recopier.
