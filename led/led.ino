#include "FastLED.h"

#define NUM_LEDS 60 // Replace with your number of LEDs
#define DATA_PIN 15 // Replace with your chosen data pin
#define LED_TYPE WS2812B

CRGB leds[NUM_LEDS];

      int a =0;
      int b = 1;
      int c =2;

int incr(int a)
{
  return (a+1)%22;
  }

void setup() {
FastLED.addLeds<LED_TYPE, DATA_PIN>(leds, NUM_LEDS);
}

void loop() {
  // put your main code here, to run repeatedly:


        a=incr(a);
          b=incr(b);
            c=incr(c);

        leds[a]= CRGB::Red;
        leds[b]= CRGB::Green;
          // Example: Set the first LED to red
        leds[c] = CRGB::Blue;
//        for(int i=3; i<22; i++)
//        {
//          leds[i]=CRGB::Green;
//        }
        FastLED.show(); // Push the color data to the LEDs
        delay(100); // Wait for half a second

}
