/**********************************************************

https://r6500.blogspot.com/2014/12/fast-pwm-on-arduino-leonardo.html                
                
                Fast PWM Test

Demostrates the generation of high speed PWM
using timers 1 and 4
There are two pieces of code:

One for pins 9, 10 and 11 using TIMER 1
with frequencies up to 62kHz

Other for pins 6 and 13 using TIMER 4
with frequencies up to 187kHz

History:
  12/12/2014 - Version 1.0
  22/12/2014 - Adding a missing OCR4C value
  

***********************************************************/

/**********************************************************
   Fast PWM on pins 9,10,11 (TIMER 1)
   
   Do not use analogWrite to pins 9, 10 or 11 if using 
   this functions as they use the same timer.
   
   Those functions will probably conflict with the 
   servo library.
   
   Uses 5 PWM frequencies between 61Hz and 62.5kHz
   
**********************************************************/

/*// Frequency modes for TIMER1
#define PWM62k   1   //62500 Hz
#define PWM8k    2   // 7812 Hz
#define PWM1k    3   //  976 Hz
#define PWM244   4   //  244 Hz
#define PWM61    5   //   61 Hz

// Direct PWM change variables
#define PWM9   OCR1A
#define PWM10  OCR1B
#define PWM11  OCR1C

// Configure the PWM clock
// The argument is one of the 5 previously defined modes
void pwm91011configure(int mode)
{
// TCCR1A configuration
//  00 : Channel A disabled D9
//  00 : Channel B disabled D10
//  00 : Channel C disabled D11
//  01 : Fast PWM 8 bit
TCCR1A=1;

// TCCR1B configuration
// Clock mode and Fast PWM 8 bit
TCCR1B=mode|0x08;  

// TCCR1C configuration
TCCR1C=0;
}

// Set PWM to D9
// Argument is PWM between 0 and 255
void pwmSet9(int value)
{
OCR1A=value;   // Set PWM value
DDRB|=1<<5;    // Set Output Mode B5
TCCR1A|=0x80;  // Activate channel
}

// Set PWM to D10
// Argument is PWM between 0 and 255
void pwmSet10(int value)
{
OCR1B=value;   // Set PWM value
DDRB|=1<<6;    // Set Output Mode B6
TCCR1A|=0x20;  // Set PWM value
}

// Set PWM to D11
// Argument is PWM between 0 and 255
void pwmSet11(int value)
{
OCR1C=value;   // Set PWM value
DDRB|=1<<7;    // Set Output Mode B7
TCCR1A|=0x08;  // Set PWM value
}*/


/**********************************************************
   Fast PWM on pins 6, 13 (High Speed TIMER 4)
   
   Do not use analogWrite to pins 6 or 13 if using 
   this functions as they use the same timer.
   
   Those functions will conflict with the 
   MSTIMER2 library.

   Uses 7 PWM frequencies between 2930Hz and 187.5kHz
   
   Timer 4 uses a PLL as input so that its clock frequency
   can be up to 96MHz on standard Arduino Leonardo.
   We limit imput frequency to 48MHz to generate 187.5kHz PWM
   If needed, we can double that up to 375kHz

**********************************************************/

// Frequency modes for TIMER4
#define PWM187k 1   // 187500 Hz
#define PWM94k  2   //  93750 Hz
#define PWM47k  3   //  46875 Hz
#define PWM23k  4   //  23437 Hz
#define PWM12k  5   //  11719 Hz
#define PWM6k   6   //   5859 Hz
#define PWM3k   7   //   2930 Hz

// Direct PWM change variables
#define PWM6        OCR4D
#define PWM13       OCR4A

// Terminal count
#define PWM6_13_MAX OCR4C

// Configure the PWM clock. The argument is one of the 7 previously defined modes.
void pwm613configure(int mode) {
    TCCR4A = 0; // TCCR4A configuration
    TCCR4B = mode; // TCCR4B configuration
    TCCR4C = 0; // TCCR4C configuration
    TCCR4D = 0; // TCCR4D configuration
    
    // PLL Configuration
    // Use 96MHz / 2 = 48MHz
    PLLFRQ = (PLLFRQ & 0xCF) | 0x30;
    //PLLFRQ = (PLLFRQ & 0xCF) | 0x10; // Will double all frequencies
    
    OCR4C = 255; // Terminal count for Timer 4 PWM
}

// Set PWM to D6 (Timer4 D). Argument is PWM between 0 and 255.
void pwmSet6(int value) {
    OCR4D = value;  // Set PWM value
    DDRD |= 1 << 7; // Set Output Mode D7
    TCCR4C |= 0x09; // Activate channel D
}

// Set PWM to D13 (Timer4 A). Argument is PWM between 0 and 255.
void pwmSet13(int value) {
    OCR4A = value;  // Set PWM value
    DDRC |= 1 << 7; // Set Output Mode C7
    TCCR4A = 0x82;  // Activate channel A
}

/*************** ADDITIONAL DEFINITIONS ******************/

// Macro to converts from duty (0..100) to PWM (0..255)
#define DUTY2PWM(x)  ((255*(x)) / 100)

/**********************************************************/

#define OUT_PIN 6
#define OUT_PIN_G 5
#define OUT_PIN_B 10
#define OUT_PIN_R 9
#define FUNC_PIN 7
#define FREQ_PIN A0
#define DEPTH_PIN A1
#define MODE_PIN A2
#define ENV_PIN A3

#define FREQ_MIN 1.0
#define FREQ_MAX 25.0

int modo = 0; // 0 - Senoidal | 1 - Triangular | 2 - Cuadrada
boolean estaActivo;

float value = 0;
float lightValue = 0;
byte lightColor = 0;
float frecuencia = FREQ_MIN; // Hz
int depth = 255, halfDepth = 127;
long inicioLoopUs = 0, inicioLoopAnteriorUs = 0;
long duracionLoopUs = 0;
int cantSamples = 0;
float angle = 0;
float increment = 0;
int angleX1000, HALF_PI_X1000, PI_X1000, THREE_FOURTHS_PI_X1000, TWO_PI_X1000;

float colores[9][3] = {{.8, .1, .0},
    {.1, .9, .05},
    {.05, .6, .5},
    {.8, .2, .7},
    {.55, .4, .0},
    {1.0, 1.0, 1.0},
    {1.0, .0, .0},
    {.0, 1.0, .0},
    {.7, .7, .0}};

void setup() {
    // Configure Timer 1 (Pins 9, 10 and 11)
    // It will operate at 62kHz
    // Valid options are: 
    //      PWM62k, PWM8k, PWM1k, PWM244 and PWM61
    //pwm91011configure(PWM62k);
    // Generate PWM at pin 11 with 30% duty
    // We need to call pwm91011configure before
    // We use here the DUTY2PWM macro
    //pwmSet11(DUTY2PWM(30));
    // Prepare pin 9 to use PWM
    // We need to call pwm91011configure before
    // For now, we set it at 0%
    //pwmSet9(0);

    // Configure Timer 4 (Pins 6 and 13)
    // It will operate at 187kHz
    // Valid options are:
    //     PWM187k, PWM94k, PWM47k, PWM23k, PWM12k, PWM6k and PWM3k
    pwm613configure(PWM187k);
    // We set a PWM value (0..255)
    pwmSet13(0);
    pwmSet6(0);

    //---------------------------------------------------

    pinMode(FUNC_PIN, INPUT_PULLUP);
    pinMode(OUT_PIN_R, OUTPUT);
    pinMode(OUT_PIN_G, OUTPUT);
    pinMode(OUT_PIN_B, OUTPUT);
    analogWrite(OUT_PIN_R, 255);
    analogWrite(OUT_PIN_G, 255);
    analogWrite(OUT_PIN_B, 255);

    increment = 0;
    modo = 0;

    HALF_PI_X1000 = HALF_PI * 1000;
    PI_X1000 = PI * 1000;
    THREE_FOURTHS_PI_X1000 = HALF_PI_X1000 + PI_X1000;
    TWO_PI_X1000 = TWO_PI * 1000;
}

void loop() { // Cuadrada
    inicioLoopAnteriorUs = inicioLoopUs;
    inicioLoopUs = micros();

    duracionLoopUs = inicioLoopUs - inicioLoopAnteriorUs;
    cantSamples = (1500000 / frecuencia) / duracionLoopUs; // Son samples por ciclo. 2000000 es para dividir a la mitad la frecuencia, sino deberia ser 1000000; frecuencia es int y no puede almacenar menos de 1hz.

    estaActivo = !digitalRead(FUNC_PIN);

    int modoPin = analogRead(MODE_PIN);
    frecuencia = mapFloat(analogRead(FREQ_PIN), 0, 1023, FREQ_MIN, FREQ_MAX);
    //modo = map(analogRead(MODE_PIN), 0, 1023, 1, 5); if (modo > 4) modo = 4;
    modo = mapModo(analogRead(MODE_PIN));
    depth = map(analogRead(DEPTH_PIN), 0, 1023, 0, 255);
    
    value = 255 - depth; // A value debe sumarsele un valor comprendido entre 0 y depth;

    increment = TWO_PI / cantSamples;
    angle += increment;
    if (angle > TWO_PI)
        angle -= TWO_PI; // En vez de poner a cero resta 2Pi, porque increment produce una vuelta irregular que no pasa siempre por el cero.

    switch (modo) {
    case 1: // SENOIDAL =======================================================
        value += (sin(angle) + 1.0) * depth / 2.0;
        lightValue = estaActivo ? value : 0;
        lightColor = modo - 1;
        break;
    case 2: // TRIANGULAR =======================================================
        halfDepth = depth / 2;
        angleX1000 = angle * 1000;

        if (angle < HALF_PI) {
            value += halfDepth + map(angleX1000, 0, HALF_PI_X1000, 0, halfDepth);
        } else if (angleX1000 >= HALF_PI_X1000 && angleX1000 < PI_X1000) {
            value += depth - map(angleX1000 - HALF_PI_X1000, 0, HALF_PI_X1000, 0, halfDepth);
        } else if (angleX1000 >= PI_X1000 && angleX1000 < THREE_FOURTHS_PI_X1000) {
            value += halfDepth - map(angleX1000 - PI_X1000, 0, HALF_PI_X1000, 0, halfDepth);
        } else if (angleX1000 >= THREE_FOURTHS_PI_X1000 && angleX1000 < TWO_PI_X1000) {
            value += map(angleX1000 - (PI_X1000 + HALF_PI_X1000), 0, HALF_PI_X1000, 0, halfDepth);
        }

        lightValue = estaActivo ? value : 0;
        lightColor = modo - 1;
        break;
        
    case 3: // VOX REPEAT PERCUSSION ==========================================
        value += (sin(sqrt((angle) * PI * 1.15)) + 1.0) * depth / 2.0;
        lightValue = estaActivo ? value : 0;
        lightColor = modo - 1;
        break;

    case 4: // CUADRADA =======================================================
        if (angle < PI)
            value += depth;
        lightValue = estaActivo ? value : 0;
        lightColor = modo - 1;
        break;

    case 5: // PATRON =======================================================
        procesarPatron();
        break;

    }

    if (value > 255) {
        Serial.print("Valor máximo PWM excedido: ");
        Serial.println(value);
        value = 255;
    } else {
        /*Serial.print(modo);
        Serial.print(", ");
        //Serial.print(modoPin);
        //Serial.print(", ");
        Serial.println(value);*/
    }

    // Este valor compensa la no-linearidad del brillo del led. Es vez de incrementar linealmente lo hace exponencialmente.
    int adjustedLightValue = (lightValue * lightValue) / 255;

    // El valor a mostrar se le resta a 255 porque el circuito funciona invertido
    analogWrite(OUT_PIN_R, 255 - adjustedLightValue * colores[lightColor][0]);
    analogWrite(OUT_PIN_G, 255 - adjustedLightValue * colores[lightColor][1]);
    analogWrite(OUT_PIN_B, 255 - adjustedLightValue * colores[lightColor][2]);

    // Ajusta el nivel de salida
    PWM6 = estaActivo ? value : 255;
}

#define PATRON_LIMITE 2000
#define VENTANA_GRABACION 1000 // milisegundos
boolean patronExistente;
byte patron[PATRON_LIMITE + 1];
word indicePatron = 0;
word contadorMuestra = 0;
int valorMuestra = 0;
word limitePatron = 0;
boolean estadoAnterior;
long timestampAnterior;
byte conteoInicioGrabacion = 0;
boolean armado = false;
boolean grabando = false;
boolean reproduciendo = false;
boolean hayGrabacion = false;

void procesarPatron() {
    long timestamp = millis();
    angleX1000 = angle * 1000;

    if (estadoAnterior != estaActivo) {
        //Serial.print("estaActivo: ");
        //Serial.println(estaActivo);

        if (armado && estaActivo) { // Inicia grabacion
            grabando = true; reproduciendo = false; armado = false; hayGrabacion = false;
            indicePatron = 0;
            contadorMuestra = 0;
            valorMuestra = 0;
            Serial.println("GRABANDO");
            
        } else if (grabando) { // Detiene grabacion
            Serial.println("DETIENE GRABACION");
            grabando = false; reproduciendo = false; armado = false; hayGrabacion = true;

        } else {
          
            if ((timestamp - timestampAnterior < VENTANA_GRABACION || (conteoInicioGrabacion == 0 && estaActivo))
            && conteoInicioGrabacion < 4) {
                timestampAnterior = timestamp;
                conteoInicioGrabacion++;
                if (conteoInicioGrabacion == 4) {
                    Serial.println("ARMADO");
                    armado = true; grabando = false; reproduciendo = false; hayGrabacion = false;
                    timestampAnterior = timestamp;
                    conteoInicioGrabacion = 0;
                }
            } else {
                conteoInicioGrabacion = 0;
            }
            
            //Serial.print("conteoInicioGrabacion: ");
            //Serial.println(conteoInicioGrabacion);

            if (hayGrabacion) {
                if (estaActivo) {
                    Serial.println("REPRODUCIENDO1");
                    reproduciendo = true;
                } else {
                    Serial.println("DETENIDO");
                    timestampAnterior = timestamp;
                    reproduciendo = false;
                }
            }            
        }
        estadoAnterior = estaActivo;
    } else if (estaActivo && hayGrabacion) {
        if (grabando) {
            if (indicePatron >= PATRON_LIMITE) {
                Serial.println("REPRODUCIENDO2");
                reproduciendo = true; grabando = false; armado = false; hayGrabacion = true;
            }
        } else {
            //Serial.println("REPRODUCIENDO3");
            reproduciendo = true; grabando = false; armado = false;
        }
    }

    if (armado) { // ARMADO --------------------------------
        if (timestamp - timestampAnterior >= 700) {
            timestampAnterior = timestamp;
        } else if (timestamp - timestampAnterior >= 650) {
            lightValue = 100;
        } else {
            //lightValue = map(analogRead(ENV_PIN), 0, 1023, 0, 255);
            lightValue = 0;
        }
        lightColor = 6;
        
    } else if (grabando) { // GRABANDO --------------------------------
        limitePatron = indicePatron;
        /*
        valorMuestra += map(analogRead(ENV_PIN), 0, 1023, 0, 255);
        if (contadorMuestra = 5) {
            patron[indicePatron] = valorMuestra / 5;
            contadorMuestra = valorMuestra = 0;
            lightValue = patron[indicePatron++];
        } else {
            contadorMuestra++;
        }*/
        patron[indicePatron] = map(analogRead(ENV_PIN), 0, 1023, 0, 255);
        lightValue = patron[indicePatron++];
        lightColor = 6;
        
    } else if (reproduciendo) { // REPRODUCIENDO --------------------------------
        value += map(patron[map(angleX1000, 0, TWO_PI_X1000, 0, limitePatron)], 0, 255, 0, depth);
        lightValue = value;
        lightColor = 5;
        
    } else if (hayGrabacion) { // --------------------------------
        if (timestamp - timestampAnterior >= 700) {
            timestampAnterior = timestamp;
        } else if (timestamp - timestampAnterior >= 650) {
            lightValue = 100;
        } else {
            lightValue = 0;
        }
        lightColor = 7;
        
    } else {
        value += depth;
        if (timestamp - timestampAnterior >= 700) {
            timestampAnterior = timestamp;
        } else if (timestamp - timestampAnterior >= 650) {
            lightValue = 100;
        } else {
            lightValue = 0;
        }
        lightColor = 8;
    }
}

int mapModo(int lectura) {
    /*if (lectura <= 120) return 1;
    else if (lectura <= 512) return 2;
    else if (lectura <= 870) return 3;
    return 4;*/
    if (lectura <= 205) return 1;
    else if (lectura <= 410) return 2;
    else if (lectura <= 615) return 3;
    else if (lectura <= 820) return 4;
    return 5;
}

float mapFloat(float x, float in_min, float in_max, float out_min, float out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
