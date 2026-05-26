#include <stdint.h>
#include <stddef.h>
#include "gd32vf103.h"
#include "drivers.h"
#include "adc.h"
#include "lcd.h"
#include "cordic-math.h"
#include "fft.h"

void delay(int milliSec, int changeValue, int* value, int* readTime);

#define BITAR 4095  // ADC upplösning 12 bitar
#define N 128       // FFT storlek, måste vara 2^7

static inline int ilog2(int n){
    int l = 0;                      //Fixed points för inbyggda system!
    while (n > 1) { n >>= 1; l++; }
    return l;
}
/* main.c - Förbättrad version för HE1034 nivå 3 (FFT)
   Viktiga ändringar:
   - Robust inverse_fft() som använder konjugat-tricket.
   - Säker skalning med int64_t vid delningar/shifts.
   - Säker chart-mappning till LCD-bredd.
   - Kommentarer kring Q-fixpoint och shifting.
*/int main(void){
    int tickCounter = 0, keyState = -1, refreshTime = 10, dummyFlag = 1, runFlag = 0;

    // Permutationstabell (inte använd här men behövs för korrekt binärreversal i vissa FFT-varianter)
    int permTable[16] = {1,4,7,14,2,5,8,0,3,6,9,15,10,11,12,13};

    int speeds[] = {1,10,100};     // Samplingshastighet (ev. använd i UI)
    int flowBuf[166] = {0};        // Buffert för tidigare värden (ej central del i FFT)

    // Initiera hårdvarudrivare
    t5omsi();                      // Timer T5 → används som regelbunden samplingstrigger
    colinit();
    l88init();
    keyinit();

    Lcd_SetType(LCD_INVERTED);
    Lcd_Init();
    LCD_Clear(WHITE);
    LCD_ShowStr(0,0,"Analog varde:",LIGHTBLUE,1);

    ADC3powerUpInit(0);            // Startar ADC-kanal 3 i kontinuerligt läge

    Complex samples[N];            // FFT använder komplexa tal (imag = 0 vid sampling)
    int sampIndex = 0;
    int raw_adc = 0;
    int magnitude = 0;
    int maxMagnitude = 0;

    const int LCD_WIDTH = 128;     // Skärmens upplösning
    const int LCD_HEIGHT = 80;

    while (1) {

        LCD_WR_Queue();            // Hanterar displaybuffert (icke-blockerande)

        if (t5expq()){             // Timer T5 → genererar jämna samplingsintervall
        	delay(7,0,0,0);            // Litet delay → samplingsloopen blir mer stabil

            raw_adc = read_adc() - 2048;   // Centrerar ADC kring noll (±2048)
            raw_adc >>= 4;                 // Skalar ned till ungefär −128..+127 → passar FFT-dynamiken

            // Spara sample i komplex array (imag=0 inför FFT)
            samples[sampIndex].real = raw_adc;
            samples[sampIndex].imag = 0;
            sampIndex++;

            // Fullt FFT-block insamlat
            if (sampIndex >= N){    
                sampIndex = 0;

                fft(samples, N);   // FFT i plats → ersätter tidsdomän med frekvensdomän

                // Hitta största magnitud för att kunna normalisera grafen vertikalt
                maxMagnitude = 0;
                for(int i = 0; i < N; i++){
                    // Beräkna magnitud |Re + jIm| med CORDIC (snabbare än sqrt)
                    magnitude = cordic_hypotenuse(samples[i].imag, samples[i].real);

                    // Skala upp med 2^4 (×16) för bättre LCD-upplösning
                    int32_t s = (int32_t)((int64_t)magnitude << 4);

                    if (s > maxMagnitude) 
                        maxMagnitude = s;  
                }

                LCD_Clear(BLACK);
                for(int i = 0; i < N; i++){	
                    magnitude = cordic_hypotenuse(samples[i].imag, samples[i].real);	//Magnituden visar hur stark frekvensen är!
                    int32_t s = (int32_t)((int64_t)magnitude << 4); // Samma skalning som ovan

                    int scaled = 0;

                    // Normalisera så högsta FFT-spiken når LCD-topp
                    if (maxMagnitude > 0){
                        scaled = (int)((int64_t)(LCD_HEIGHT - 1) * s / maxMagnitude);
                        if (scaled > LCD_HEIGHT - 1) scaled = LCD_HEIGHT - 1;
                        if (scaled < 0) scaled = 0;
                    }

                    // Mappar FFT-index → LCD-X-koordinat
                    int x1 = (i * LCD_WIDTH) / N;
                    int x2 = ((i + 1) * LCD_WIDTH) / N;

                    if (x2 <= x1) x2 = x1 + 1;                // Säkerställ minst 1 pixel bredd
                    if (x2 > LCD_WIDTH-1) x2 = LCD_WIDTH-1;  // Klipp mot skärmens kanter

                    int y1 = LCD_HEIGHT - 1; // Baslinje
                    int y2 = y1 - scaled;    // Uppåt
                    if (y2 < 0) y2 = 0;
                    LCD_DrawLine(x1, y1, x2, y2, WHITE);     // Rita stapeln
                }
                inverse_fft(samples, N);

                for(int i = 0; i < N; i++){		// Tidsdomänssignal efter invers FFT
                    int32_t v = samples[i].real;

                    // Mappning från [-128..127] → [0..LCD_HEIGHT-1]
                    // Ger en tydlig vågform utan clipping
                    int y = ((v + 128) * (LCD_HEIGHT - 1)) / 255;
                    if (y < 0) y = 0;
                    if (y > LCD_HEIGHT - 1) y = LCD_HEIGHT - 1;

                    int x = (i * LCD_WIDTH) / N;

                    LCD_DrawPoint(x, y, GREEN);  // Rita en punkt per sample
                }
            }
        }
    }
    return 0;
}
void delay(int milliSec, int changeValue, int* value, int* readTime){
        int delayMS = 0;	// Använder T5-expirationer → stabil timing.
        while(delayMS < milliSec) {
    
                if (t5expq()) {
                        delayMS++;

                        // Valfritt räknarmodus — påverkar inte FFT-logiken
                        if(changeValue) {	//   changeValue = 1 används när funktionen ska räkna upp en extern variabel samtidigt.
                                (*(value))++;

                                // Wrap-around för att undvika overflow
                                if((*(value)) > 10000000) {
                                        *value = 0;
                                        *readTime = 0;
                                }
                        }                            
                }
        };
}