# Traitement d'images (ENSPY · 5GI · 2026–2027)

Implémentation en **C** des fonctions du cours de traitement d'images (122 fonctions, uniquement celles du cours), par un groupe de 5 membres. Chaque membre code son lot, le teste et le pousse sur **sa** branche. La responsable d'intégration fusionne ensuite dans `main`.

Votre lot et la liste de vos fonctions sont dans le document de répartition envoyé par la responsable d'intégration.

## Démarrage (une seule fois par poste)

```
git clone https://github.com/LagrangeKengfack/traitement_images-5GI.git
cd traitement_images-5GI
git config core.hooksPath .githooks     # active les garde-fous (commits sans mention d'IA, push sur sa branche seulement)
git config user.name "Votre Nom"
git config user.email "adresse-liee-a-votre-compte-github"
git switch mN/prenom                    # votre branche, par exemple m3/abraham
```

## Au quotidien

```
make test                               # compile et lance tous les tests
git add <vos fichiers>                  # pas de "git add ."
git commit -m "lotN: ajoute <fonction>"
git push
```

Quand votre lot est terminé et poussé, ouvrez **une pull request** vers `main` : sur GitHub, cliquez sur le bandeau jaune « Compare & pull request » (ou onglet Pull requests > New pull request), base : `main`, compare : votre branche, titre `lotN: ...`, description : fonctions livrées + commandes `make` et `make test`, puis « Create pull request ». Ne la fusionnez pas vous-même : la responsable d'intégration s'en charge.

Ne poussez jamais sur `main` ni sur la branche d'un autre.

**Aucune IA ne doit apparaître comme contributeur** : pas de ligne `Co-Authored-By` ni « Generated with … » dans vos commits. Si votre outil d'IA en ajoute, demandez-lui de se retirer.

Avec **CLion** : File > Open, choisir le dossier `traitement_images-5GI` ; CLion lit `CMakeLists.txt`.

## Structure

| Dossier | Contenu |
|---|---|
| `include/tdi.h` | Types communs (`Image`, `ImageF`, `TdiStatus`, `TdiBord`). Ne pas modifier. |
| `include/lotN.h` | Déclarations des fonctions du lot N (à créer par le membre). |
| `src/lotN/` | Code du lot N. `src/common/` : allocation des images. |
| `tests/lotN/` | Tests du lot N (`test_*.c`), avec les macros de `tests/tdi_test.h`. |
| `images/` | Images d'exemple (PGM/PPM) pour les tests. |
