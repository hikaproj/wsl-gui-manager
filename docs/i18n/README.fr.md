# WSL GUI Manager (Français)

Application de bureau Windows native et légère pour gérer WSL2. Écrite uniquement en C++17 et API Win32 (sans Electron, WebView2, Qt ni .NET).

- Éditeur : Hikaproj
- Version : 1.1.2
- Licence : MIT License
- Langues : 日本語 / English / 简体中文 / 繁體中文 / 한국어 / Español / Français / Deutsch

## Nouveautés de la v1.1.0
- v1.1.2 : les boutons, les cases à cocher et la liste du tableau de bord utilisent désormais les contrôles natifs standard de Windows avec une mise en page basée sur les métriques de police, corrigeant les boutons noirs, le texte et les chiffres tronqués et les icônes déformées ; la barre latérale utilise une navigation textuelle épurée et la véritable icône app.ico.
- Correctif v1.1.1 : correction du blocage de l'installateur et du désinstalleur à 0 % lors d'une mise à jour depuis la v1.0.0. `--quit` n'est envoyé qu'à la v1.1.0 ou plus récente, chaque commande d'arrêt de processus a un délai maximal de 4 secondes et chaque étape écrit sa progression dans le journal.
- Refonte complète en Fluent Design : barre latérale avec icônes vectorielles, en-tête de page, cartes arrondies, cartes KPI et lignes de cartes de distributions, interrupteurs animés et boutons Fluent personnalisés.
- Thème clair / sombre qui suit Windows automatiquement ou se règle sur Système / Clair / Sombre dans les Paramètres, le bouton de thème de la barre latérale et le menu de la zone de notification ; barre de titre sombre DWM, coins arrondis et demande de Mica sous Windows 11, couleur d'accentuation du système.
- Volet ancré et repliable d'aperçu des commandes et de journal (barre de progression, pastille colorée du code de sortie) ; barres de défilement fines.
- L'installateur distingue première installation / mise à jour (vX.Y.Z -> v1.1.0) / réinstallation (réparation), ferme proprement l'application en cours (`--quit` -> `taskkill /T` -> `/F`) et conserve réglages et modèles ; le désinstalleur permet de supprimer ou non les réglages et journaux (conservés par défaut).
- Ressources et scripts MSIX ; un .msix non signé doit être signé (auto-signé et approuvé, ou Store) avant installation.
- Nouvelle option `--quit`. Les réglages sont dans `%APPDATA%\WSL-GUI-Manager\settings.ini` (ceux de la v1.0.0 sont importés automatiquement au premier lancement).

## Fonctions

- **Tableau de bord** : distributions installées avec état, version WSL, marque de distribution par défaut, emplacement du VHDX et taille du disque ; recherche instantanée ; Démarrer / Arrêter (`--terminate`) / Redémarrer / Tout arrêter (`--shutdown`) / Définir par défaut (`--set-default`) / Déplacer (`--manage --move`) / Désinscrire (`--unregister`) / Changer la version WSL (`--set-version`) ; boîte de dialogue Ouvrir un terminal (application de terminal, `--user`, `--cd`, `--shell-type`, `--exec`, `--system`) et ouverture de `\\wsl.localhost\<Distribution>` dans l'Explorateur.
- **Installer** : liste `wsl --list --online` avec recherche et toutes les options de `wsl --install` (`--distribution`, `--name`, `--location`, `--from-file`, `--version`, `--vhd-size`, `--fixed-vhd`, `--web-download`, `--no-launch`, `--no-distribution`, `--enable-wsl1`, `--inbox`, ainsi que le `--install` de base pour un système sans WSL). L'aperçu de la commande se met à jour en direct ; copie ou exécution immédiate.
- **Importer / Exporter / Gérer** : `--export` (tar ou `--vhd`), `--import` (`--vhd`, `--version`), `--import-in-place` et `--manage` (`--move`, `--set-sparse`, `--set-default-user`, `--resize`). Inclut un assistant de compactage de VHDX qui génère un script PowerShell élevé (`Optimize-VHD -Mode Full`, ou `diskpart compact vdisk` en secours).
- **Modèles** : parcourir, rechercher, ajouter par copie ou référencer, et supprimer les modèles téléchargés (`.tar`, `.tar.gz`, `.tgz`, `.tar.xz`, `.txz`, `.tar.zst`, `.wsl`, `.vhdx`). Utiliser un modèle pré-remplit l'écran Importer ou Installer.
- **Monter disque / VHD** : toutes les options de `wsl --mount` (`--vhd`, `--bare`, `--type`, `--options`, `--partition`, `--name`), `wsl --unmount` (chemin précis ou tout) et liste des disques physiques.
- **Éditeur de configuration** : édition par formulaire des 42 clés de `.wslconfig` (`[wsl2]`, `[general]`, `[experimental]`) et des 19 clés de `wsl.conf` (`[automount]`, `[network]`, `[interop]`, `[user]`, `[boot]`, `[gpu]`, `[time]`) avec descriptions en 8 langues, validation, valeurs par défaut, mentions Windows 11, aperçu du fichier brut et sauvegarde `.bak` avant l'enregistrement. Les commentaires et clés inconnues sont conservés.
- **Système** : `wsl --status`, `--version`, `--help`, `--update` (`--pre-release`, `--web-download`), `--set-default-version`, `--shutdown`, `--system`, `--debug-shell`, `hostname -I` et un exécuteur de commandes pour des arguments `wsl.exe` arbitraires.
- **Paramètres de l'application et zone de notification (barre d'état)** :
  - Changement immédiat de la langue (8 langues).
  - Dossier des modèles, emplacement d'installation par défaut et application de terminal.
  - Résidence dans la zone de notification via `Shell_NotifyIconW` : la fermeture (X) ou la réduction garde l'application dans la barre d'état (activé par défaut, désactivable), avec une bulle discrète une fois par session.
  - Clic gauche ou double-clic sur l'icône pour restaurer la fenêtre.
  - Menu contextuel natif localisé : Ouvrir la fenêtre, sous-menu par distribution (Ouvrir un terminal, Démarrer, Arrêter, Ouvrir dans l'Explorateur), Tout arrêter, Modèles, Paramètres, Quitter.
  - Pastille d'état sur l'icône : verte si une distribution est en cours, grise si toutes sont arrêtées.
  - Icône restaurée automatiquement après un redémarrage de l'Explorateur (`TaskbarCreated`).
  - **Démarrage avec Windows** : écrit `"WSL GUI Manager.exe" --tray` dans `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` (sans droits d'administrateur), disponible dans les Paramètres et comme composant du programme d'installation.
  - **Instance unique** via le mutex `Local\WSLGuiManager.SingleInstance` ; un second lancement restaure la fenêtre existante (sortie silencieuse avec `--tray`).
  - Prise en charge DPI Per-Monitor V2.

## Ligne de commande

| Argument | Description |
| --- | --- |
| `--tray` | Démarrer caché dans la zone de notification |
| `--minimized` | Démarrer réduit dans la barre d'état |
| `--distro <nom>` | Présélectionner une distribution au démarrage |
| `--version` | Afficher la version |
| `--help` | Afficher l'aide |

## Icônes

`assets/app-icon.svg` est le design vectoriel original (tuile ardoise arrondie, grille de plan, invite de terminal `>_`, arc dégradé représentant la connexion WSL2 et panneaux de fenêtre superposés). `scripts/make-icon.py` produit avec anticrénelage les tailles 16 / 20 / 24 / 32 / 48 / 64 / 128 / 256 px dans `assets/app.ico` (ARGB 32 bits, 256 px compressé en PNG) ainsi que les variantes de barre d'état `assets/tray-running.ico` et `assets/tray-stopped.ico` (16 / 20 / 24 / 32 / 48 px).

## Compilation et tests

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

- `scripts/build-windows.sh` : compilation croisée avec MinGW-w64.
- `scripts/test-linux.sh` : tests unitaires du noyau (384 vérifications : construction et échappement des commandes, analyse UTF-16LE/UTF-8, aller-retour et validation INI, stockage des modèles, paramètres, modèle de barre d'état et arguments, complétude de 349 clés / 2,792 cellules en 8 langues et zéro emoji).
- `python3 scripts/check-emoji.py .` : vérifie l'absence d'emoji dans le dépôt.

## Documentation

- [Couverture des commandes WSL](../wsl-command-coverage.md)
- [CHANGELOG](../../CHANGELOG.md)

## Licence

MIT License - Copyright (c) 2026 Hikaproj. Voir [LICENSE](../../LICENSE) et [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md).
