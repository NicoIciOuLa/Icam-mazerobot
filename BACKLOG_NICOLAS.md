# Backlog Nicolas — Week-end 26-27 avril 2026

## 1. Contexte

**Objectif principal : la main droite doit rouler dans le labyrinthe réel le mercredi 29 avril pour la démonstration.**

**Objectif secondaire (si le reste tourne) : commencer le portage BFS + Dijkstra en C++ pour la compétition du 4 mai.**

Le rapport final se rend le **29 avril 23h59**. Ce que tu livres avant le **lundi 27 matin** sera intégré au Chapter V.C :
- Si la main droite tourne le dimanche soir → rapport écrit "validated on target hardware"
- Sinon → rapport écrit "designed and integrated, final validation during improvement week"

Règle pragmatique : **que ça compile et que ça tourne. On améliore ensuite.**

---

## 2. Architecture du code

3 couches, chaque couche ne parle qu'à celle du dessous.

| Couche | Fichier(s) | Responsabilité |
|---|---|---|
| 3 — Navigation | `right_hand.h` / `right_hand.cpp` | Décision (où aller) |
| 2 — Mouvements | `mouvements.h` / `mouvements.cpp` | Primitives (avancer case, tourner 90°, centrer) |
| 1 — Hardware | `hardware.h` / `hardware.cpp` | Capteurs, moteurs, I2C, encodeurs |
| Config | `config.h` | Tous les pins, adresses I2C, seuils, vitesses |
| Main | `robot_main.ino` | `setup()`, `loop()`, master flowchart |

**Règle absolue** : ne jamais appeler `analogWrite`, `pulseIn`, `Wire.xxx`, `pcfX.digitalWrite` ailleurs que dans `hardware.cpp`. Si tu as besoin d'une nouvelle fonction bas niveau, tu l'ajoutes dans `hardware.h` / `hardware.cpp` et les autres couches l'appellent.

---

## 3. Setup environnement (samedi matin, ~1h)

### 3.1 Installer Git

Télécharge : https://git-scm.com/download/win

Installation : **Next** partout, SAUF sur l'écran **"Choosing the default editor"** où tu sélectionnes **"Use Visual Studio Code as Git's default editor"**.

### 3.2 Installer VS Code

Télécharge : https://code.visualstudio.com/

Install standard, Next partout.

### 3.3 Extensions VS Code

Dans VS Code, icône **Extensions** (4 carrés à gauche de la fenêtre). Cherche et installe :

- **Arduino** par **moozzyk**
- **C/C++** par **Microsoft**
- **GitHub Pull Requests** par **GitHub**

### 3.4 Cloner le repo

Ouvre un terminal PowerShell Windows (clic droit sur le bureau → Ouvrir dans le terminal). Place-toi dans ton dossier Documents :

```
cd Documents
git clone https://github.com/titouanlipovac/Icam-mazerobot.git
cd Icam-mazerobot
```

Quand GitHub demande de s'authentifier, fais-le via le navigateur (popup automatique).

Ensuite dans VS Code : **File → Open Folder → Icam-mazerobot**. Accepte "Yes, I trust the authors".

### 3.5 Installer Arduino IDE + bibliothèques ESP8266

1. Télécharge Arduino IDE 2.x : https://www.arduino.cc/en/software
2. Ouvre Arduino IDE → **File → Preferences → Additional Boards Manager URLs**, colle :
   ```
   https://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```
3. **Tools → Board → Boards Manager** → cherche `esp8266` → installe **esp8266 by ESP8266 Community**
4. **Tools → Manage Libraries** → cherche et installe **"PCF8574 library" par Rob Tillaart**
5. **Tools → Board → ESP8266 Boards → NodeMCU 1.0 (ESP-12E Module)**

### 3.6 Test compilation

1. Arduino IDE → **File → Open** → `Icam-mazerobot/code/robot_main/robot_main.ino`
2. Clique **Verify** (coche en haut à gauche)
3. Si ça compile sans erreur → environnement OK
4. Si erreur sur `PCF8574.h` → vérifie que la lib est installée et que le board est bien NodeMCU 1.0
5. Autre erreur → WhatsApp groupe avec message d'erreur complet

---

## 4. Comprendre le code existant (30 min)

Ouvre les fichiers **dans cet ordre** :

1. `config.h` — tous les pins et paramètres, source de vérité
2. `hardware.h` puis `hardware.cpp` — couche matérielle (I2C, HC-SR04, encodeurs, moteurs)
3. `mouvements.h` puis `mouvements.cpp` — primitives (avancer_case, tourner_90, centrer)
4. `right_hand.h` puis `right_hand.cpp` — algo de décision
5. `robot_main.ino` — orchestration setup/loop

**Tu as une question sur le code ?** WhatsApp groupe, n'attends pas.

---

## 5. ⚠️ Avertissement important — Switches RX/TX

Les encodeurs sont câblés sur **RX (GPIO3) et TX (GPIO1)**, avec des **switches physiques** pour pouvoir flasher le code.

**Procédure obligatoire à chaque flashage** :
1. **Switches OFF** (déconnectent les encodeurs)
2. Upload du code via Arduino IDE
3. Une fois upload terminé, **Switches ON** (reconnectent les encodeurs)

**Conséquence** : tant que les switches sont ON, **Serial.print ne marchera pas** (GPIO1/3 sont occupées par les encodeurs). Donc pour debugger un test qui utilise les encodeurs, tu n'auras pas de Serial Monitor. Solutions possibles :
- Tester d'abord sans encodeurs (switches OFF), avec Serial.print à fond
- Puis tester avec encodeurs (switches ON), en regardant le comportement physique du robot

---

## 6. Vérification initiale (samedi, 30 min)

Avant de toucher à quoi que ce soit :

### 6.1 Scanner I2C

Arduino IDE → **File → Examples → Wire → i2c_scanner**. Upload sur l'ESP8266, ouvre Serial Monitor (115200 bauds). Tu dois voir apparaître :

- `0x24` (PCF8574 U19 : moteurs + IR)
- `0x25` (PCF8574 U25 : TRIG ultrasons)
- `0x68` (MPU-6050)

Si une adresse manque → câblage I2C à revérifier avec Evan.

### 6.2 Mesure de l'entraxe

Dans `config.h`, la constante `ENTRAXE_MM` est estimée à **110 mm** (distance entre le point de contact des 2 roues). C'est probablement inexact. Mesure précisément au pied à coulisse sur le robot réel et ajuste `ENTRAXE_MM`. Recalcule ensuite `TICKS_PAR_90` :

```
TICKS_PAR_90 = (π × ENTRAXE_MM / 4) / 0.259
```

Exemple : ENTRAXE_MM = 115 → TICKS_PAR_90 = (π × 115 / 4) / 0.259 ≈ 349

---

## 7. Tests unitaires progressifs (samedi matin/après-midi, 3-4h)

On construit la confiance étage par étage. **Ne passe pas à l'étape suivante tant que la précédente ne marche pas.**

### 7.1 Test I2C moteurs (10 min)

Dans `code/tests/`, crée un sketch `test_moteurs` (Fichier `test_moteurs.ino` dans un dossier du même nom).

Objectif : vérifier que le L298N répond, que les 2 moteurs tournent dans le **bon sens**. Avance 2s, stop 2s, recule 2s, stop 2s, en boucle.

Résultat attendu : le robot avance puis recule. Si un moteur tourne à l'envers, **inverse les 2 fils du moteur au niveau du L298N** (pas le code).

### 7.2 Test HC-SR04 (15 min)

Sketch `test_hcsr04`. Lit les 3 capteurs toutes les 500 ms et affiche les distances.

Résultat attendu : en posant la main à 10 cm du capteur, la distance lue est entre 9 et 11. Si lecture = 0 systématique → TRIG ou ECHO mal câblé.

### 7.3 Test encodeurs (20 min) — **switches ON, pas de Serial**

Sketch `test_encodeurs` minimal qui :
1. Fait tourner les 2 moteurs à `VITESSE_CROISIERE` pendant **exactement 1 seconde**
2. Puis stoppe tout
3. Clignote la LED onboard (GPIO2 / D4 sur NodeMCU... attention ça conflicte avec PIN_ECHO_AVANT) **N** fois, où **N = ticks_gauche / 100**

Si après 1s à pleine vitesse tu vois ~7 clignotements (700 ticks), c'est cohérent avec la spec (971 ticks/tour × ~0.75 tour/s environ). Si 0 clignotement → encodeurs HS.

**Alternative plus simple** : après le test, **coupe les switches**, upload un petit sketch qui print juste la valeur finale des compteurs. Puis recommande. Faisable mais fastidieux. Demande à Titouan si tu veux une meilleure méthode.

### 7.4 Test mv_avancer_case (30 min)

Sketch qui appelle `hw_init()` puis `mv_avancer_case()` une seule fois, puis stop définitif.

Pose le robot au sol, marque la position de départ. Lance. Mesure la distance parcourue.

**Objectif** : 20 cm ± 1 cm. Si trop court ou trop long, ajuste `TICKS_PAR_CASE` dans `config.h` proportionnellement :

```
nouveau_TICKS = ancien_TICKS × (20 / distance_réelle_cm)
```

Refais 5 essais consécutifs. Quand tu as 5 essais dans la tolérance, c'est calibré.

### 7.5 Test mv_tourner_90 (30 min)

Même démarche avec les rotations. Repère de départ (ligne au sol face à un mur), lance `mv_tourner_droite_90()`, mesure l'angle réel (rapporteur ou bien visuellement alignement avec un autre mur).

Ajuste `TICKS_PAR_90` de la même façon, jusqu'à avoir 90° ± 3°. Fais-le pour les DEUX sens (droite et gauche) car les moteurs peuvent avoir des rendements légèrement différents.

### 7.6 Test IR finish line (15 min)

Sketch qui lit `hw_read_finish_line()` toutes les 200 ms et allume la LED onboard si `true`.

Passe une bande réfléchissante rouge devant le capteur → la LED doit s'allumer. Si l'inverse (LED allumée hors bande, éteinte sur bande), inverse le `== LOW` en `== HIGH` dans `hw_read_finish_line()`.

---

## 8. Test main droite complet (samedi soir / dimanche matin, 2h)

Une fois toutes les primitives calibrées :

1. Pose le robot à l'entrée du labyrinthe (configuration au choix de Titouan/Lucien)
2. Flash `robot_main.ino`
3. **Switches ON** (encodeurs actifs)
4. Lâche le robot

**Problèmes classiques et solutions** :

| Symptôme | Diagnostic probable | Action |
|---|---|---|
| Le robot dévie en avançant | Mauvais centrage HC-SR04 | Ajuster `MARGE_CENTRAGE_CM` et `VITESSE_CORRECTION` dans config.h |
| Le robot rentre dans le mur | `SEUIL_MUR_CM` trop petit OU HC-SR04 qui renvoie 0 | Augmenter seuil, ou vérifier réception echo |
| Le robot tourne trop / pas assez | Calibration `TICKS_PAR_90` à refaire | Répéter 7.5 |
| Le robot ne détecte pas la finish line | Câblage IR ou logique inversée | Voir 7.6 |
| Le robot semble ignorer une ouverture | `SEUIL_MUR_CM` trop grand | Baisser seuil (12 cm peut-être) |

**Committe sur Git régulièrement** dès que quelque chose marche :

```
git add .
git commit -m "Calibration mv_avancer_case: TICKS_PAR_CASE=780"
git push
```

---

## 9. Dimanche — Amélioration : correction sensorielle post-rotation

Si la main droite tourne basique, on améliore la précision.

**Principe** : après un `mv_tourner_90()`, le robot devrait être parfaitement aligné avec les nouveaux murs. On vérifie en lisant les HC-SR04 gauche et droit :
- Si les deux distances sont approximativement égales → aligné, OK
- Si une différence > seuil → corriger en tournant légèrement dans le sens qui égalise

**Implémentation** : ajouter une fonction `mv_align_on_walls()` dans `mouvements.cpp`, appelée après chaque rotation dans `right_hand.cpp`.

Squelette :
```
void mv_align_on_walls() {
  long dg = hw_read_distance_gauche();
  long dd = hw_read_distance_droit();
  if (dg == 0 || dd == 0) return;   // pas de mur des 2 côtés, rien à faire

  long diff = dg - dd;
  if (abs(diff) < 2) return;        // déjà aligné

  // Tourner légèrement vers le côté le plus loin pour égaliser
  // TODO : PWM court, puis relire, boucler
}
```

Travaille dessus en fin de dimanche si le reste tourne.

---

## 10. Lundi 27 avril — Point de contrôle

**Avant la réunion du lundi, je dois voir sur GitHub** :

- [ ] `config.h` ajusté aux vraies valeurs du robot (entraxe, TICKS_PAR_CASE, TICKS_PAR_90 calibrés)
- [ ] `hw_read_finish_line()` validée en test
- [ ] Au moins une **vidéo courte (30s)** du robot qui fait un tronçon du labyrinthe en main droite
- [ ] Commits réguliers dans la journée, messages clairs ("Calibration X", "Fix Y", etc.)

**Si tu es bloqué sur un point** : tu perds pas 2h seul. WhatsApp groupe au bout de 30 min maxi de blocage.

---

## 11. Commandes Git que tu vas utiliser

**Au début de chaque session de travail** (récupère les modifs des autres) :
```
git pull
```

**Quand tu as fini une étape qui marche** :
```
git add .
git commit -m "Description courte de ce que tu as fait"
git push
```

**Si `git push` échoue avec "rejected"** → fais `git pull` d'abord, puis retente `git push`.

**Si tu casses quelque chose et veux revenir à la dernière version qui marchait** :
```
git checkout .
```
(annule toutes les modifs non committées)

---

## 12. Contacts

- WhatsApp groupe projet : **pour toute question, même bête**.
- Titouan : dispo samedi-dimanche. Préviens avant d'appeler.

Bon week-end. Fais en sorte que le robot roule lundi matin.
