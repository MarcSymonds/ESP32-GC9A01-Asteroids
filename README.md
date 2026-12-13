# Asteroids using an ESP32-S3 and a GC9A01A circular display

An (incomplete) version of the Asteroids game using an ESP32-S3 and a GC9A01A circular display.

Things to do:-
* Detect when the ship hits a rock. At the moment, they just fly through.
* Add the flying saucers to shoot at the player.
* Add sound (potentially), Using a MAX98357A I2S digital amplifier.

The numbers at the top and bottom are just some debug (note that the font doesn't show punctuation characters like **.** or **:** ) :- 
* R *num*  M *num*  P *num*\
    Number of rocks.\
    Number of missiles fired by the user.\
    Number of particles from explosions. 

    The numbers are the bottom are a fraction of the time between frames, and the FPS (27.8 in this case).
  
<img width="415" height="512" alt="20261211_162552" src="https://github.com/user-attachments/assets/e82faba2-3a9c-4c28-9732-99ced3742ddd" />


## Useful links 

Hyperspace font: https://www.fontspace.com/hyperspace-font-f18038

Sounds: https://classicgaming.cc/classics/asteroids/sounds

Convert TTF font to Arduino GFX font: https://rop.nl/truetype2gfx/
