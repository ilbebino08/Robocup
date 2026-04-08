# 🔧 Guida alla Calibrazione del Robot

## 📍 Dove si trova il codice di calibrazione

Il codice di calibrazione si trova in **`src/main.cpp`** alle righe **324-378** nel `case CALIBRA:`.

## 🎯 Stato attuale

### ✅ **ATTIVA - Calibrazione Linea Nera** (righe 326-343)
```cpp
//CALIBRAZIONE LINEA NERA
digitalWrite(LED_R, LOW);
digitalWrite(LED_V, LOW);
digitalWrite(LED_G, LOW);

if(IR_board.utils.calibration())
{
  digitalWrite(LED_V, HIGH);  // LED Verde = successo
  delay(2000);
  digitalWrite(LED_V, LOW);
}
else
{
  digitalWrite(LED_R, HIGH);  // LED Rosso = errore
  while(1);                   // blocca il robot
}
```
**Funziona:** Calibra i sensori IR per rilevare la linea nera

---

### ❌ **COMMENTATA - Calibrazione Verdi** (righe 345-374)
```cpp
//CALIBRAZIONE VERDI

/*digitalWrite(LED_R, LOW);
digitalWrite(LED_V, HIGH);
digitalWrite(LED_G, LOW);

delay(1000);
while(digitalRead(ST_PULS));  // aspetta pressione pulsante

delay(1000);
digitalWrite(LED_V, LOW);
digitalWrite(LED_R, HIGH);
delay(200);
IR_board.utils.greenSxCalibration();  // calibra verde sinistro
delay(200);
digitalWrite(LED_R, LOW);
digitalWrite(LED_V, HIGH);

while(digitalRead(ST_PULS));  // aspetta pressione pulsante

delay(1000);
digitalWrite(LED_V, LOW);
digitalWrite(LED_G, HIGH);
delay(200);
IR_board.utils.greenDxCalibration();  // calibra verde destro
delay(200);
digitalWrite(LED_G, LOW);

delay(2500);*/
```
**Stato:** Commentata - rimuovi `/*` e `*/` per riattivarla

---

## 🚀 Come attivare la modalità calibrazione

### 1. **Accesso alla modalità CALIBRA**
La modalità CALIBRA viene attivata nello stato `ATTESA` (riga ~306):
```cpp
case ATTESA:
    if(!digitalRead(ST_PULS)) {  // se premi il pulsante START
        delay(200);
        if(!digitalRead(ST_PULS)) {
            stato = CALIBRA;  // passa a calibrazione
        }
    }
```

### 2. **Sequenza di calibrazione**
1. Robot in stato **ATTESA**
2. Premi il **pulsante START** (ST_PULS = pin 25)
3. Il robot entra in modalità **CALIBRA**
4. **Calibrazione linea nera** si avvia automaticamente
5. Se attivi la calibrazione verdi (decommentando), segue la procedura guidata dai LED

---

## 🔓 Per riattivare la calibrazione dei verdi

### Opzione 1: Rimuovi i commenti manualmente
Vai a `src/main.cpp` righe 347-374 e rimuovi `/*` all'inizio e `*/` alla fine.

### Opzione 2: Modifica condizionale
Aggiungi un flag per abilitare/disabilitare la calibrazione verdi:

```cpp
#define CALIBRA_VERDI  // <-- aggiungi questa linea in cima al file

// Nel case CALIBRA:
#ifdef CALIBRA_VERDI
    // codice calibrazione verdi qui
#endif
```

---

## 📊 Funzioni di calibrazione disponibili

Le funzioni sono fornite dalla libreria **sensorBoard**:

| Funzione | Descrizione |
|----------|-------------|
| `IR_board.utils.calibration()` | Calibra sensori IR per linea nera |
| `IR_board.utils.greenSxCalibration()` | Calibra rilevamento verde sinistro |
| `IR_board.utils.greenDxCalibration()` | Calibra rilevamento verde destro |

---

## 💡 LED di feedback

Durante la calibrazione i LED indicano lo stato:

| LED | Stato |
|-----|-------|
| 🔴 **Rosso** | Pronto per calibrazione / Errore |
| 🟢 **Verde** | Calibrazione completata con successo |
| 🟡 **Giallo** | In attesa / Procedura in corso |

---

## ⚠️ Note importanti

1. **La calibrazione linea nera è SEMPRE attiva** quando premi il pulsante in ATTESA
2. **La calibrazione verdi è COMMENTATA** - devi decommentare per usarla
3. Durante la calibrazione verdi:
   - Prima calibra il sensore **SINISTRO** (LED rosso acceso)
   - Premi il pulsante per confermare
   - Poi calibra il sensore **DESTRO** (LED verde acceso)
   - Premi il pulsante per confermare
4. Dopo la calibrazione, il robot torna in stato **ATTESA**

---

## 🛠️ Procedura completa di calibrazione

### Calibrazione Linea Nera (attiva):
1. Posiziona il robot sulla linea nera
2. Premi il pulsante START
3. Attendi LED verde (2 secondi)
4. Calibrazione completata

### Calibrazione Verdi (se riattivata):
1. Completa prima la calibrazione linea nera
2. Posiziona il sensore SX sul verde
3. Premi il pulsante quando LED rosso acceso
4. Posiziona il sensore DX sul verde  
5. Premi il pulsante quando LED verde acceso
6. Attendi 2.5 secondi
7. Calibrazione completata

---

## 📝 Modifica consigliata

Se vuoi un controllo più granulare, potresti separare le due calibrazioni:
- **Pressione breve** → Calibra solo linea nera
- **Pressione lunga (>2s)** → Calibra anche i verdi

Codice esempio:
```cpp
case ATTESA:
    if(!digitalRead(ST_PULS)) {
        unsigned long t_press = millis();
        while(!digitalRead(ST_PULS));  // attendi rilascio
        unsigned long press_duration = millis() - t_press;
        
        if(press_duration > 2000) {
            calibra_verdi_enabled = true;  // pressione lunga
        }
        stato = CALIBRA;
    }
```
