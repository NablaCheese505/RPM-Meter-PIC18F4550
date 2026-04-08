#include "18f4550.h"    
#Fuses HSPLL, NOWDT, NOPROTECT, MCLR, NOLVP, NODEBUG, USBDIV, PLL2, CPUDIV1, VREGEN
#use delay(clock=48M)

#include "MLCD.c"

// Variables globales
volatile long contador = 0;   // Contador de pulsos (pulsos por revolución)
volatile long contador_temp = 0;  // Contador temporal para cálculo de RPM
volatile int ticks_12_5ms = 0;      // Cada interrupción de Timer1 ocurre cada 12.5 ms
volatile short flag_actualizar_LCD = 0;  // Bandera para actualizar la pantalla LCD
int16 RPM = 0;  // Variable para almacenar las RPM calculadas

// Rutina de servicio de interrupción externa para INT0 (RB0)
#INT_EXT
void ext_isr() {
   contador++;  // Incrementa el contador en cada pulso
}

// Rutina de interrupción para Timer1
#INT_TIMER1
void timer1_isr() {
   // Recargar Timer1 para un periodo de 12.5 ms (18750 ticks a 1.5MHz)
   set_timer1(65536 - 18750);

   ticks_12_5ms++;  // Incrementa el contador de ticks
   if (ticks_12_5ms >= 80) {  // 80 * 12.5ms = 1 segundo
      contador_temp = contador;  // Almacena el número de pulsos en el último segundo
      contador = 0;  // Resetea el contador para el siguiente periodo
      flag_actualizar_LCD = 1;  // Marca que se debe actualizar el LCD
      ticks_12_5ms = 0;  // Resetea el contador de ticks
   }
}

void main() {
   set_tris_b(0x01);    // RB0 como entrada para el sensor de encoder (INT0)
   set_tris_d(0x00);    // PORTD como salida para el LCD

   lcd_init();
   lcd_gotoxy(1, 1);
   lcd_putc("VELOCIDAD MOTOR");

   // Configuración de la interrupción externa INT0 (RB0)
   enable_interrupts(INT_EXT);
   ext_int_edge(H_TO_L);  // Configura el flanco de bajada para INT0
   enable_interrupts(GLOBAL);  // Habilita las interrupciones globales

   // Configuración del Timer1:
   // El Timer1 está configurado para generar una interrupción cada 12.5 ms
   setup_timer_1(T1_INTERNAL | T1_DIV_BY_8);  // Modo interno con prescaler 1:8
   set_timer1(65536 - 18750);  // Pre-carga para 12.5 ms
   enable_interrupts(INT_TIMER1);  // Habilita la interrupción de Timer1

   while(TRUE) {
      if (flag_actualizar_LCD) {
         flag_actualizar_LCD = 0;

         // C�lculo de las RPM:
         // El sensor genera 20 pulsos por revolución, por lo que el cálculo de RPM es:
         // RPM = (60 * pulsos contados en 1 segundo) / 20
         // Simplificando la f�rmula: RPM = (60 / 20) * pulsos contados = 3 * pulsos contados
         RPM = contador_temp * 3;

         // Muestra las RPM en el LCD
         lcd_gotoxy(1, 2);
         printf(lcd_putc, "RPM: %lu    ", RPM);
      }
   }
}
