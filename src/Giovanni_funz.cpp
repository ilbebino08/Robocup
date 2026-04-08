#include <Arduino.h>
#include "robot.h"
#include "functions.h"

// FUNZIONI SENSORI LASER - ASSEGNAZIONE NUOVI INDIRIZZI I2C

void setID() {
  // all reset
  digitalWrite(SHT_LOX1, LOW);    
  digitalWrite(SHT_LOX2, LOW);
  digitalWrite(SHT_LOX3, LOW);    
  digitalWrite(SHT_LOX4, LOW);
  digitalWrite(SHT_LOX5, LOW);
  //digitalWrite(SHT_LOX6, LOW);
  
  delay(10);
  // all unreset
  digitalWrite(SHT_LOX1, HIGH);
  digitalWrite(SHT_LOX2, HIGH);
  digitalWrite(SHT_LOX3, HIGH);
  digitalWrite(SHT_LOX4, HIGH);
  digitalWrite(SHT_LOX5, HIGH); 
  //digitalWrite(SHT_LOX6, HIGH);
  delay(10);

  // activating LOX1 and resetting LOX2
  digitalWrite(SHT_LOX1, HIGH);
  digitalWrite(SHT_LOX2, LOW);
  digitalWrite(SHT_LOX3, LOW);
  digitalWrite(SHT_LOX4, LOW);
  digitalWrite(SHT_LOX5, LOW);
  //digitalWrite(SHT_LOX6, LOW);
  
  // initing LOX1
  if(!lox1.begin(LOX1_ADDRESS)) {
    Serial.println(F("Failed to boot VL53L0X n. 1"));
    digitalWrite(LED_G, HIGH);
    while(1);
  }
  delay(10);

  // activating LOX2
  digitalWrite(SHT_LOX2, HIGH);
  delay(10);

  //initing LOX2
  if(!lox2.begin(LOX2_ADDRESS)) {
    Serial.println(F("Failed to boot VL53L0X n. 2"));
    digitalWrite(LED_G, HIGH);
    while(1);
  }

  // activating LOX3
  digitalWrite(SHT_LOX3, HIGH);
  delay(10);

  if(!lox3.begin(LOX3_ADDRESS)) {
    Serial.println(F("Failed to boot VL53L0X n. 3"));
    digitalWrite(LED_G, HIGH);
    while(1);
  }
  delay(10);

  // activating LOX4
  digitalWrite(SHT_LOX4, HIGH);
  delay(10);

  //initing LOX4
  if(!lox4.begin(LOX4_ADDRESS)) {
    Serial.println(F("Failed to boot VL53L0X n. 4"));
    digitalWrite(LED_G, HIGH);
    while(1);
  }

// activating LOX5
  digitalWrite(SHT_LOX5, HIGH);
  delay(10);

  //initing LOX5 - sensore frontale
  
   if(!lox5.begin(LOX5_ADDRESS)) {
    Serial.println(F("Failed to boot VL53L0X n. 5"));
    digitalWrite(LED_G, HIGH);
    while(1);
  }
  lox5.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_HIGH_SPEED);  // imposta sens. frontale modalità alta velocità 20 ms
                                                                  //questa modalità riduce leggermente l'accuratezza lettura   

    // activating LOX6
  //digitalWrite(SHT_LOX6, HIGH);
  //delay(10);

  //initing LOX6 - sensore pallina
  
   /*if(!lox6.begin(LOX6_ADDRESS)) {
    Serial.println(F("Failed to boot VL53L0X n. 6"));
    digitalWrite(LED_G, HIGH);
    while(1);
  }*/
}



void read_tof_sensors() {// lettura sensori e restituzione misure in un array

  lox1.rangingTest(&measure1, false); // pass in 'true' to get debug data printout!
  lox2.rangingTest(&measure2, false); // pass in 'true' to get debug data printout!
  lox3.rangingTest(&measure3, false); // pass in 'true' to get debug data printout!
  lox4.rangingTest(&measure4, false); // pass in 'true' to get debug data printout!
  

  // copia nell'array i valori letti dai TOF
  // se fuori range, il valore è maggiore di 8000
  
    dist_read[0] = measure1.RangeMilliMeter;            // tof destra front
    dist_read[1] = measure2.RangeMilliMeter;            // tof destra retro
    dist_read[2] = measure3.RangeMilliMeter;            // tof sinistra front
    dist_read[3] = measure4.RangeMilliMeter;            // tof sinistra retro
    
}

void read_tof_sensors_sx() {            // lettura sensori e restituzione misure in un array

  lox3.rangingTest(&measure3, false); // pass in 'true' to get debug data printout!
  lox4.rangingTest(&measure4, false); // pass in 'true' to get debug data printout!
  

  // copia nell'array i valori letti dai TOF
  // se fuori range, il valore è maggiore di 8000
 
   dist_read[2] = measure3.RangeMilliMeter;         // tof f_sx
   dist_read[3] = measure4.RangeMilliMeter;         // tof r_sx
    
    
}

void read_tof_sx_front()                            // lettura sensore anteriore sx
{
  lox3.rangingTest(&measure3, false); // pass in 'true' to get debug data printout!
  dist_read[2] = measure3.RangeMilliMeter;          // tof frontale sx
}

void read_tof_front(){                          //sensore frontale letto separatamente per velocizzare

  lox5.rangingTest(&measure5, false);           // pass in 'true' to get debug data printout!
  dist_read[4] = measure5.RangeMilliMeter;      //copia valore nall'array letture tof
}

// ****************** FUNZIONE CERCA L'USCITA SEGUENDO IL PERIMETRO
void wall_follower()
{
  line_position = IR_board.line();
  IR_board.setCheckColor(1);
  t_room = millis();
  
  if(line_position > -1000 && line_position < 1000)
  {
    avanti(0,0);
    t_room = millis();
    do
    {
      avanti(20,0);
      line_position = IR_board.line();
      if(IR_board.checkColor() == HIGH)
      {
        mem_room = 1;                                   // ricorda di aver visto l'argento
        break;
      }
    }while(millis() - t_room < 1000);

  }

  if(mem_room == 1)
  {
    digitalWrite(LED_V, HIGH);
    avanti(0,0);
    delay(300);
    do{
    mot_sx.writeMicroseconds(ZERO_SX-400);     // torna indietro
    mot_dx.writeMicroseconds(ZERO_DX+400);
    mot_post.writeMicroseconds(ZERO_B+400);
    read_tof_sensors();
    }while(dist_read[2] < 200 || dist_read[0] < 200);    // torna indietro finchè i TOF front_laterali si scoprono
    delay(2000);                                        // prosegui indietro ancora un secondo
    avanti(20,20);
    delay(2500);
    avanti(20,0);
    delay(1500);
    avanti(0,0); 
    mem_room = 0; 
    t_room = millis(); 
  }

  if((millis() - t_room >= 1000) && mem_room == 0)
  {
    stato = START;
    room_complet = 1; 
    exit_green = 1;               // memoria disabilitazione verdi per 4s
    t_room_complet = millis();    // timer disabilitazione verdi 4s    
  }


  read_tof_sx_front();
  
  if(dist_read[2] < 60) dist_read[2] = 60;        //50
  if(dist_read[2] > 90) dist_read[2] = 90;        //120


  float wa = map(dist_read[2], 60, 90, 20, -20);        //0.1 - 28
  avanti(30, wa);
 
  
  read_tof_front();
  
  if(dist_read[4] < 180)
  {
    do{
    mot_sx.writeMicroseconds(ZERO_SX+300);     // gira destra - evita angolo parete, ma non vede pedana
    mot_dx.writeMicroseconds(ZERO_DX+200);
    mot_post.writeMicroseconds(ZERO_B-100);
    read_tof_sensors_sx();
    if(dist_read[2] > 300)  break;            // se vede un'uscita, esci da while
    
    read_tof_front();
    }while(dist_read[4] < 180);               // ripeti ciclo finchè minore di 180 mm
  }

  /* CONTROLLO SWITCH SX */

  /* CONTROLLO SWITCH SX per evitare PEDANA*/

  if((digitalRead(sw1) == LOW) || (digitalRead(sw2) == LOW))                   //se premuto sw sinistro o destro
  
  {
    // CONTROLLO PRESENZA PEDANA o SPONDA CON TOF FRONTALE

    read_tof_front();
    if(dist_read[4] < 80)                         //se presente sponda (distanza da sponda < 80 (gira di più)         
    {
      mot_sx.writeMicroseconds(ZERO_SX-200);      // torna indietro
      mot_dx.writeMicroseconds(ZERO_DX+200);
      mot_post.writeMicroseconds(ZERO_B+200);
      delay(1400);
      unsigned long t_rot = millis();             //ricorda tempo
      do
      {
        mot_sx.writeMicroseconds(ZERO_SX+200);    // gira destra 
        mot_dx.writeMicroseconds(ZERO_DX+100);
        mot_post.writeMicroseconds(ZERO_B-100);
      
      }while(millis()-t_rot < 2200);              // ripeti se meno di 2.2s
    }

    else                                          //se non vista sponda
    {
    
      mot_sx.writeMicroseconds(ZERO_SX-200);     // torna indietro
      mot_dx.writeMicroseconds(ZERO_DX+200);
      mot_post.writeMicroseconds(ZERO_B+200);
      delay(1200);
      unsigned long t_rot = millis();             //ricorda tempo
      do
      {
        mot_sx.writeMicroseconds(ZERO_SX+200);     // gira destra 
        mot_dx.writeMicroseconds(ZERO_DX+100);
        mot_post.writeMicroseconds(ZERO_B-100);
      
      }while(millis()-t_rot < 1200);              // ripeti se meno di 1.2s

      t_rot = millis();
      
      do
      {
        avanti(30,0);
      }while(millis()-t_rot < 1000);        
      
    }
 }

}

/* SETTORE 1, IL ROBOT CERCA LE PALLINE SEGUENDO IL PERIMETRO*/

void find_balls()
{

  digitalWrite(LED_V, LOW);
  digitalWrite(LED_G, HIGH);

  if(entry_room == 0)
  {
    entry_room = 1;                   // memoria ingresso stanza - esegue una sola volta
    avanti (20,0);
    delay(1600);
    avanti(0,0);

    read_tof_sensors_sx();            // il robot, una volta trovata la linea argento, verifica presenza di pareti vicine o meno
    da = dist_read[2];

    if(da > 250)                      // se non c'è pedana a lato o parete vicina, il robot gira e si allinea alla parete
    {                                               
      avanti (20,-20);
      delay(2700);

      t_entry_room = millis();      //attiva timer tempo max per trovare parete laterale

      do
      {
        read_tof_sensors_sx();
        da = dist_read[2];
        dp = dist_read[3]+10;
        avanti (20, 0);
      }while(da > 130 && millis() - t_entry_room < 5000);     //ripeti fino a quando la distanza da parte > 130 e tempo minore di 5 sec                                   
     
      millis_room = millis();
                                                
     }
   }

  segui_parete_sx(60);
  line_position = IR_board.line();
  IR_board.setCheckColor(1);
  
  
  if(line_position > -1000 && line_position < 1000)   // se trova qualsiasi linea, il robot gira e torna nella stanza
  {
    digitalWrite(LED_V, HIGH);
    avanti(0,0);
    delay(300);

    t_rear = millis();
    

    do
    {
      mot_sx.writeMicroseconds(ZERO_SX-340);     // torna indietro con leggera sterzata verso l'interno per allontanarsi parete
      mot_dx.writeMicroseconds(ZERO_DX+400);
      mot_post.writeMicroseconds(ZERO_B+400);
      line_position = IR_board.line();
    }while(millis() - t_rear < 1500);    // ripeti per 1.2s
      
    t_rear = millis();
    
    do{
    mot_sx.writeMicroseconds(ZERO_SX-340);     // torna indietro con leggera sterzata verso l'interno per allontanarsi parete
    mot_dx.writeMicroseconds(ZERO_DX+400);
    mot_post.writeMicroseconds(ZERO_B+400);
   
    read_tof_sensors();                                        //lettura tof
    }while((dist_read[0] < 200) && (millis()-t_rear < 2500));  // torna indietro finchè il TOF laterale dx si scopre
                                                               // per un tempo massimo di 4 secondi 
    
    delay(2000);                            // prosegui indietro ancora due secondi
    avanti(20,20);                          //gira dx
    delay(2500);          
    avanti(20,0);                           //avanti
    delay(1500);
    avanti(0,0); 
 }

  /* CONTROLLO SWITCH SX per evitare PEDANA*/

  if((digitalRead(sw1) == LOW) || (digitalRead(sw2) == LOW))                   //se premuto sw sinistro o destro
  
  {
    // CONTROLLO PRESENZA PEDANA o SPONDA CON TOF FRONTALE

    read_tof_front();
    if(dist_read[4] < 80)                         //se presente sponda (distanza da sponda < 80 (gira di più)         
    {
      mot_sx.writeMicroseconds(ZERO_SX-200);      // torna indietro
      mot_dx.writeMicroseconds(ZERO_DX+200);
      mot_post.writeMicroseconds(ZERO_B+200);
      delay(1400);
      unsigned long t_rot = millis();             //ricorda tempo
      do
      {
        mot_sx.writeMicroseconds(ZERO_SX+200);    // gira destra 
        mot_dx.writeMicroseconds(ZERO_DX+100);
        mot_post.writeMicroseconds(ZERO_B-100);
      
      }while(millis()-t_rot < 2200);              // ripeti se meno di 2.2s
    }

    else                                          //se non vista sponda
    {
    
      mot_sx.writeMicroseconds(ZERO_SX-200);     // torna indietro
      mot_dx.writeMicroseconds(ZERO_DX+200);
      mot_post.writeMicroseconds(ZERO_B+200);
      delay(1200);
      unsigned long t_rot = millis();             //ricorda tempo
      do
      {
        mot_sx.writeMicroseconds(ZERO_SX+200);     // gira destra 
        mot_dx.writeMicroseconds(ZERO_DX+100);
        mot_post.writeMicroseconds(ZERO_B-100);
      
      }while(millis()-t_rot < 1200);              // ripeti se meno di 1.2s

      t_rot = millis();
      
      do
      {
        avanti(30,0);
      }while(millis()-t_rot < 1000);        
      
    }
 }


  //read_tof_ball();

  if(dist_read[5] < 65)
  {
    for(int i = 150; i >= 0; i--)
    {
      mot_sx.writeMicroseconds(ZERO_SX+i);     // rallentamento progressivo motori
      mot_dx.writeMicroseconds(ZERO_DX-i);
      mot_post.writeMicroseconds(ZERO_B-i);
      delay(25);
    }
    delay(200);
    mot_sx.writeMicroseconds(ZERO_SX-200);     // retromarcia a tempo
    mot_dx.writeMicroseconds(ZERO_DX+200);
    mot_post.writeMicroseconds(ZERO_B+200);
    delay(2000);                               // 1800
    mot_sx.writeMicroseconds(ZERO_SX);         // ferma motori
    mot_dx.writeMicroseconds(ZERO_DX);
    mot_post.writeMicroseconds(ZERO_B);
    
    for(int i = 0; i <= 70; i++)           // apertura pinza
    {
      s1.write(i);
      delay(10);
    }

    for(int i = 175; i >= 35; i--)        // abbassa braccio
    {
      s2.write(i);
      delay(10);
    }

    for(int i = 70; i >= 5; i--)           // chiusura pinza
    {
      s1.write(i);
      delay(10);
    }

    for(int i = 35; i <= 175; i++)        // alza braccio
    {
      s2.write(i);
      delay(10);
    }

    if((digitalRead(sens_condt) == HIGH) && count_balls < 2)      //controllo pallina non metallica e se meno di due
    {
      mot_sx.writeMicroseconds(ZERO_SX+400);     // gira a dx
      mot_dx.writeMicroseconds(ZERO_DX+400);
      mot_post.writeMicroseconds(ZERO_B+400);
      delay(1000);
      mot_sx.writeMicroseconds(ZERO_SX);        // stop motori
      mot_dx.writeMicroseconds(ZERO_DX);
      mot_post.writeMicroseconds(ZERO_B);
      for(int i = 175; i >= 35; i--)            //rilascia pallina a lato
      {
        s2.write(i);
        delay(10);
      }

      for(int i = 5; i <= 70; i++)
      {
        s1.write(i);
        delay(10);
      }

      for(int i = 35; i <= 175; i++)
      {
        s2.write(i);
        delay(10);
      }

      for(int i = 70; i >= 0; i--)
      {
        s1.write(i);
        delay(10);
      }                               // il robot si gira verso dx, abbassa il braccio, sgancia la pallina morta

      mot_sx.writeMicroseconds(ZERO_SX-400);     // gira a sx
      mot_dx.writeMicroseconds(ZERO_DX-400);
      mot_post.writeMicroseconds(ZERO_B+400);
      delay(1000);      
    }      

    else room_sect = 3;             // ingresso terzo settore - consegna palline (PALLINA METALLICA)

    
  }

}

void find_balls_random()
{
  line_position = IR_board.line();
  IR_board.setCheckColor(1);
  

  if(curva_random == 1)
  {
    t_curva_random = millis();                                  // timer per gestione livello sterzata
    curva_random = 2;
  }

  if((curva_random == 2) && (millis()-t_curva_random >= 5000))
  {
    mot_sx.writeMicroseconds(ZERO_SX-150);    // gira destra 
    mot_dx.writeMicroseconds(ZERO_DX-300);
    mot_post.writeMicroseconds(ZERO_B-150);
    delay(2200);
    curva_random = 0;
  }

  else  segui_parete_sx(120);                                 // segui parete a distanza 120 mm
  
  if(line_position > -1000 && line_position < 1000)   // se trova qualsiasi linea, il robot gira e torna nella stanza
  {
    digitalWrite(LED_V, HIGH);
    avanti(0,0);
    delay(300);

    t_rear = millis();
    

    do
    {
      mot_sx.writeMicroseconds(ZERO_SX-340);     // torna indietro con leggera sterzata verso l'interno per allontanarsi parete
      mot_dx.writeMicroseconds(ZERO_DX+400);
      mot_post.writeMicroseconds(ZERO_B+400);
      line_position = IR_board.line();
    }while(millis() - t_rear < 1500);    // ripeti per 1.2s
      
    t_rear = millis();
    
    do{
    mot_sx.writeMicroseconds(ZERO_SX-340);     // torna indietro con leggera sterzata verso l'interno per allontanarsi parete
    mot_dx.writeMicroseconds(ZERO_DX+400);
    mot_post.writeMicroseconds(ZERO_B+400);
   
    read_tof_sensors();                                        //lettura tof
    }while((dist_read[0] < 200) && (millis()-t_rear < 2500));  // torna indietro finchè il TOF laterale dx si scopre
                                                               // per un tempo massimo di 4 secondi 
    
    delay(2000);                            // prosegui indietro ancora due secondi
    avanti(20,20);                          //gira dx
    delay(2500);          
    avanti(20,0);                           //avanti
    delay(1500);
    avanti(0,0); 
 }

  /* CONTROLLO SWITCH SX per evitare PEDANA*/

  if((digitalRead(sw1) == LOW) || (digitalRead(sw2) == LOW))                   //se premuto sw sinistro o destro
  
  {
    // CONTROLLO PRESENZA PEDANA o SPONDA CON TOF FRONTALE

    read_tof_front();
    if(dist_read[4] < 120)                         //se presente sponda (distanza da sponda < 80 (gira di più)         
    {
      mot_sx.writeMicroseconds(ZERO_SX-200);      // torna indietro
      mot_dx.writeMicroseconds(ZERO_DX+200);
      mot_post.writeMicroseconds(ZERO_B+200);
      delay(1400);
      unsigned long t_rot = millis();             //ricorda tempo

      if(dir_random < 2)
      {
      
        do
        {
            mot_sx.writeMicroseconds(ZERO_SX+300);    // gira destra 
            mot_dx.writeMicroseconds(ZERO_DX+150);
            mot_post.writeMicroseconds(ZERO_B-150);
            dir_random++;
          }while(millis()-t_rot < 2200);              // ripeti se meno di 2.2s
          dir_random++;
      }

      if(dir_random == 3)
      {
        do
        {
            mot_sx.writeMicroseconds(ZERO_SX+300);    // gira destra 
            mot_dx.writeMicroseconds(ZERO_DX+150);
            mot_post.writeMicroseconds(ZERO_B-150);
            dir_random++;
          }while(millis()-t_rot < 2800);              // ripeti se meno di 2.8s
          dir_random = 0;
          curva_random = 1;
      }
      
    }

    else                                          //se non vista sponda
    {
    
      mot_sx.writeMicroseconds(ZERO_SX-200);     // torna indietro
      mot_dx.writeMicroseconds(ZERO_DX+200);
      mot_post.writeMicroseconds(ZERO_B+200);
      delay(1200);
      unsigned long t_rot = millis();             //ricorda tempo
      do
      {
        mot_sx.writeMicroseconds(ZERO_SX+200);     // gira destra 
        mot_dx.writeMicroseconds(ZERO_DX+100);
        mot_post.writeMicroseconds(ZERO_B-100);
      
      }while(millis()-t_rot < 1200);              // ripeti se meno di 1.2s

    }

      
 }


  //read_tof_ball();

  if(dist_read[5] < 65)
  {
    for(int i = 150; i >= 0; i--)
    {
      mot_sx.writeMicroseconds(ZERO_SX+i);     // rallentamento progressivo motori
      mot_dx.writeMicroseconds(ZERO_DX-i);
      mot_post.writeMicroseconds(ZERO_B-i);
      delay(25);
    }
    delay(200);
    mot_sx.writeMicroseconds(ZERO_SX-200);     // retromarcia a tempo
    mot_dx.writeMicroseconds(ZERO_DX+200);
    mot_post.writeMicroseconds(ZERO_B+200);
    delay(2000);                               // 1800
    mot_sx.writeMicroseconds(ZERO_SX);         // ferma motori
    mot_dx.writeMicroseconds(ZERO_DX);
    mot_post.writeMicroseconds(ZERO_B);
    
    for(int i = 0; i <= 70; i++)           // apertura pinza
    {
      s1.write(i);
      delay(10);
    }

    for(int i = 175; i >= 35; i--)        // abbassa braccio
    {
      s2.write(i);
      delay(10);
    }

    for(int i = 70; i >= 5; i--)           // chiusura pinza
    {
      s1.write(i);
      delay(10);
    }

    for(int i = 35; i <= 175; i++)        // alza braccio
    {
      s2.write(i);
      delay(10);
    }

    if((digitalRead(sens_condt) == HIGH) && count_balls < 2)      //controllo pallina non metallica e se meno di due
    {
      mot_sx.writeMicroseconds(ZERO_SX+400);     // gira a dx
      mot_dx.writeMicroseconds(ZERO_DX+400);
      mot_post.writeMicroseconds(ZERO_B+400);
      delay(1000);
      mot_sx.writeMicroseconds(ZERO_SX);        // stop motori
      mot_dx.writeMicroseconds(ZERO_DX);
      mot_post.writeMicroseconds(ZERO_B);

      if(digitalRead(sens_condt) == LOW)
      {
        room_sect = 3;
        goto termina;
      }
      
      for(int i = 175; i >= 35; i--)            //rilascia pallina a lato
      {
        s2.write(i);
        delay(10);
      }

      for(int i = 5; i <= 70; i++)
      {
        s1.write(i);
        delay(10);
      }

      for(int i = 35; i <= 175; i++)
      {
        s2.write(i);
        delay(10);
      }

      for(int i = 70; i >= 0; i--)
      {
        s1.write(i);
        delay(10);
      }                               // il robot si gira verso dx, abbassa il braccio, sgancia la pallina morta

      mot_sx.writeMicroseconds(ZERO_SX-400);     // gira a sx
      mot_dx.writeMicroseconds(ZERO_DX-400);
      mot_post.writeMicroseconds(ZERO_B+400);
      delay(1000);      
    }      

    else room_sect = 3;             // ingresso terzo settore - consegna palline (PALLINA METALLICA)
    
    termina:
    delayMicroseconds(1);    
  }
}


void put_balls()            /* ********* CONSEGNA PALLINE ************ */
{
  digitalWrite(LED_V, HIGH);
  digitalWrite(LED_G, LOW);
   
  line_position = IR_board.line();                    //lettura linea
  IR_board.setCheckColor(1);
  
  
  if(line_position > -1000 && line_position < 1000)   // se trova qualsiasi linea, il robot gira e torna nella stanza
  {
    digitalWrite(LED_V, HIGH);
    avanti(0,0);
    delay(300);

    t_rear = millis();
    

    do
    {
      mot_sx.writeMicroseconds(ZERO_SX-340);     // torna indietro con leggera sterzata verso l'interno per rientro stanza
      mot_dx.writeMicroseconds(ZERO_DX+400);
      mot_post.writeMicroseconds(ZERO_B+400);
      line_position = IR_board.line();
    }while(millis() - t_rear < 1500);    // ripeti per 1.5s
      
    t_rear = millis();
    
    do{
    mot_sx.writeMicroseconds(ZERO_SX-340);     // torna indietro con leggera sterzata verso l'interno per allontanarsi parete
    mot_dx.writeMicroseconds(ZERO_DX+400);
    mot_post.writeMicroseconds(ZERO_B+400);
   
    read_tof_sensors();                                        //lettura tof
    }while((dist_read[0] < 200) && (millis()-t_rear < 2500));  // torna indietro finchè il TOF laterale dx si scopre
                                                               // per un tempo massimo di 2.5 secondi 
    
    delay(2000);                            // prosegui indietro ancora due secondi
    avanti(20,20);                          //gira dx
    delay(2500);          
    avanti(20,0);                           //avanti
    delay(1500);
    avanti(0,0); 
 }

  segui_parete_sx(60);

  
  if((c == 1) && (count_balls < 2))            // ** se visto verde e meno di due palline trovate **
  {
    mot_sx.writeMicroseconds(ZERO_SX+200);     // avanti un po'
    mot_dx.writeMicroseconds(ZERO_DX-200);
    mot_post.writeMicroseconds(ZERO_B-200);
    delay(600);
    mot_sx.writeMicroseconds(ZERO_SX);     // stop motori
    mot_dx.writeMicroseconds(ZERO_DX);
    mot_post.writeMicroseconds(ZERO_B);
    delay(20);
    mot_sx.writeMicroseconds(ZERO_SX-300);     // gira sx 
    mot_dx.writeMicroseconds(ZERO_DX-300);
    mot_post.writeMicroseconds(ZERO_B+150);
    delay(2000);
    mot_sx.writeMicroseconds(ZERO_SX);     // stop motori
    mot_dx.writeMicroseconds(ZERO_DX);
    mot_post.writeMicroseconds(ZERO_B);
    delay(20);
    mot_sx.writeMicroseconds(ZERO_SX+200);     // avanti un po' per appoggiarsi alla pedana
    mot_dx.writeMicroseconds(ZERO_DX-200);
    mot_post.writeMicroseconds(ZERO_B-200);
    delay(1800);
    mot_sx.writeMicroseconds(ZERO_SX);     // stop motori
    mot_dx.writeMicroseconds(ZERO_DX);
    mot_post.writeMicroseconds(ZERO_B);
    for(int i = 175; i >= 60; i--)
    {
      s2.write(i);
      delay(10);
    }

    for(int i = 0; i <= 70; i++)
    {
      s1.write(i);
      delay(10);
    }

    for(int i = 60; i <= 175; i++)
    {
      s2.write(i);
      delay(10);
    }

    for(int i = 70; i >= 0; i--)
    {
      s1.write(i);
      delay(10);
    }

    count_balls++;
    c = 0;                  // azzeramento memoria visto verde
    
    mot_sx.writeMicroseconds(ZERO_SX-200);     // torna indietro
    mot_dx.writeMicroseconds(ZERO_DX+200);
    mot_post.writeMicroseconds(ZERO_B+200);
    delay(1400);
    
   unsigned long t_rot = millis();             //ricorda tempo
      do
      {
        mot_sx.writeMicroseconds(ZERO_SX+200);     // gira destra 
        mot_dx.writeMicroseconds(ZERO_DX+100);
        mot_post.writeMicroseconds(ZERO_B-100);
      
      }while(millis()-t_rot < 2000);

      room_sect =  1;                              // ritorna in cerca_palle
    
  }
    

 if((c == 2) && (count_balls >= 2))            // ** se visto rosso e due palline trovate **
  {
    mot_sx.writeMicroseconds(ZERO_SX+200);     // avanti un po'
    mot_dx.writeMicroseconds(ZERO_DX-200);
    mot_post.writeMicroseconds(ZERO_B-200);
    delay(600);
    mot_sx.writeMicroseconds(ZERO_SX);         // stop motori
    mot_dx.writeMicroseconds(ZERO_DX);
    mot_post.writeMicroseconds(ZERO_B);
    delay(20);
    mot_sx.writeMicroseconds(ZERO_SX-300);     // gira sx 
    mot_dx.writeMicroseconds(ZERO_DX-300);
    mot_post.writeMicroseconds(ZERO_B+150);
    delay(2000);
    mot_sx.writeMicroseconds(ZERO_SX);         // stop motori
    mot_dx.writeMicroseconds(ZERO_DX);
    mot_post.writeMicroseconds(ZERO_B);
    delay(20);
    mot_sx.writeMicroseconds(ZERO_SX+200);     // avanti un po' per appoggiarsi alla pedana
    mot_dx.writeMicroseconds(ZERO_DX-200);
    mot_post.writeMicroseconds(ZERO_B-200);
    delay(1800);
    mot_sx.writeMicroseconds(ZERO_SX);         // stop motori
    mot_dx.writeMicroseconds(ZERO_DX);
    mot_post.writeMicroseconds(ZERO_B);
    for(int i = 175; i >= 60; i--)              //azionamento braccio per consegna pallina
    {
      s2.write(i);
      delay(10);
    }

    for(int i = 0; i <= 70; i++)
    {
      s1.write(i);
      delay(10);
    }

    for(int i = 60; i <= 175; i++)
    {
      s2.write(i);
      delay(10);
    }

    for(int i = 70; i >= 0; i--)
    {
      s1.write(i);
      delay(10);
    }

    count_balls++;
    c = 0;                                     // azzeramento memoria visto rosso
    
    mot_sx.writeMicroseconds(ZERO_SX-200);     // torna indietro
    mot_dx.writeMicroseconds(ZERO_DX+200);
    mot_post.writeMicroseconds(ZERO_B+200);
    delay(1400);
    
   unsigned long t_rot = millis();             //ricorda tempo
      do
      {
        mot_sx.writeMicroseconds(ZERO_SX+200);     // gira destra 
        mot_dx.writeMicroseconds(ZERO_DX+100);
        mot_post.writeMicroseconds(ZERO_B-100);
      
      }while(millis()-t_rot < 2000);

      room_sect =  4;                              // stato room in cerca uscita
    
  }
  
  
  
  
  /* CONTROLLO SWITCH SX per evitare PEDANA*/

  if((digitalRead(sw1) == LOW) || (digitalRead(sw2) == LOW))                   //se premuto sw sinistro
  
  {
    // CONTROLLO PRESENZA PEDANA CON TOF FRONTALE

    read_tof_front();
    if(dist_read[4] < 100)
    {
      mot_sx.writeMicroseconds(ZERO_SX-200);     // torna indietro
      mot_dx.writeMicroseconds(ZERO_DX+200);
      mot_post.writeMicroseconds(ZERO_B+200);
      delay(1400);
      unsigned long t_rot = millis();             //ricorda tempo
      do
      {
        mot_sx.writeMicroseconds(ZERO_SX+200);     // gira destra 
        mot_dx.writeMicroseconds(ZERO_DX+100);
        mot_post.writeMicroseconds(ZERO_B-100);
      
      }while(millis()-t_rot < 2200);              // ripeti se meno di 2.2s
    }

    else
    {
    
      mot_sx.writeMicroseconds(ZERO_SX-200);     // torna indietro
      mot_dx.writeMicroseconds(ZERO_DX+200);
      mot_post.writeMicroseconds(ZERO_B+200);
      delay(1200);
      unsigned long t_rot = millis();             //ricorda tempo
      do
      {
        mot_sx.writeMicroseconds(ZERO_SX+200);     // gira destra 
        mot_dx.writeMicroseconds(ZERO_DX+100);
        mot_post.writeMicroseconds(ZERO_B-100);
      
      }while(millis()-t_rot < 1200);              // ripeti se meno di 1.2s
        
      mot_sx.writeMicroseconds(ZERO_SX+200);     // avanti 2s
      mot_dx.writeMicroseconds(ZERO_DX-200);
      mot_post.writeMicroseconds(ZERO_B-200);
      delay(2000);
      mot_sx.writeMicroseconds(ZERO_SX);        // stop motori
      mot_dx.writeMicroseconds(ZERO_DX);
      mot_post.writeMicroseconds(ZERO_B);
      as7341.enableLED(true);                   //accendi led spectral AS7341
      delay(200);
      c = box_color();                          //riconosci colore
      as7341.enableLED(false);                  //spengi led 
    }
 }


}


/* FUNZIONE PER RICONOSCIMENTO COLORE PEDANA - Rosso o verde */

int box_color()                               //riconosci colore
                                              //restituisce 1 se colore verde, 2 se colore rosso, 0 nessun colore
{

  int color_mem;                                //ricorda colore


  if (!as7341.readAllChannels(readings)){
    Serial.println("Error reading all channels!");
    return 0;
  }

  for(uint8_t i = 0; i < 12; i++) {
    if(i == 4 || i == 5) continue;
    // we skip the first set of duplicate clear/NIR readings
    // (indices 4 and 5)
    counts[i] = as7341.toBasicCounts(readings[i]);
  }

  Serial.print("F1 415nm : ");
  Serial.println(counts[0]);
  Serial.print("F2 445nm : ");
  Serial.println(counts[1]);            // lunghezza d'onda blu
  Serial.print("F3 480nm : ");
  Serial.println(counts[2]);            // lunghezza d'onda verde
  Serial.print("F4 515nm : ");
  Serial.println(counts[3]);
  Serial.print("F5 555nm : ");
  // again, we skip the duplicates  
  Serial.println(counts[6]);
  Serial.print("F6 590nm : ");          // lunghezza d'onda rosso
  Serial.println(counts[7]);
  Serial.print("F7 630nm : ");
  Serial.println(counts[8]);
  Serial.print("F8 680nm : ");
  Serial.println(counts[9]);
  Serial.print("Clear    : ");
  Serial.println(counts[10]);
  Serial.print("NIR      : ");
  Serial.println(counts[11]);

  Serial.println();

  float blu = (counts[1] + counts[2]) /2;                 //media valori blu
  float verde = (counts[3] + counts[6]) /2;               //media valori verde
  float rosso = (counts[7] + counts[8] + counts[9]) / 3;  //media valori rosso
  
 
  if ((verde > blu+0.05) && (verde > rosso+0.075))
  {
    color_mem = 1;                                        //ricorda verde
  }

  else if ((rosso > blu+0.05) && (rosso > verde+0.075))
  {
    color_mem = 2;                                        //ricorda rosso
  }

  else
  {
    color_mem = 0;                                        //nessuno dei due colori
  }

  return color_mem;                                       //resituisci valore colore rilevato

}
