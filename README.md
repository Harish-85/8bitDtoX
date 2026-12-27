## A 8bitdo 2c wireless controller D-Input to X-input converter with macro support for the l4 and r4 keys.


### What this program does
  #### 1. Emulate a xbox controller while the 8bitdo is in dinput mode

  In 8bit do wired controller this program is ment for, you can swap to D input mode by unplugging your controller , and plugging it back in while holding the 'B' button
  You can go back to x input mode by doing the same while holding the X button
  
  #### 2. Bind any key from your keyboard or mouse to the l4 and r4 buttons
  Since we can only bind the keys to some keys on the game pad itself when in xinput mode, this lets us bind it to any keyboard or mouse aciton.


## How to use.
1. Start the background daemon
 ```./8bitdoDtoX-cli start ```
2. Stop the background daemon
 ```./8bitdoDtoX-cli stop ```
3. Record L4 key action
   ```./8bitdoDtoX-cli rec-l4 ```
   and wait a second and press the button you want to be bound to the l4 key
5. Record R4 key action
   ```./8bitdoDtoX-cli rec-r4 ```
   and wait a second and press the button you want to be bound to the l4 key

This is tested to work in Hollow Knight Silksong

## Dislaimer
This is a learning and hobby project and it is also my first time writing in C . So i can't guarantee this works in the best possible way. 
