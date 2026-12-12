
//---------------- LCD CONNECTIONS -------------------

sbit LCD_RS at RC0_bit;
sbit LCD_EN at RC1_bit;
sbit LCD_D4 at RD4_bit;
sbit LCD_D5 at RD5_bit;
sbit LCD_D6 at RD6_bit;
sbit LCD_D7 at RD7_bit;

sbit LCD_RS_Direction at TRISC0_bit;
sbit LCD_EN_Direction at TRISC1_bit;
sbit LCD_D4_Direction at TRISD4_bit;
sbit LCD_D5_Direction at TRISD5_bit;
sbit LCD_D6_Direction at TRISD6_bit;
sbit LCD_D7_Direction at TRISD7_bit;


//---------------- GAME SETTINGS ----------------------

#define MAX_LEVEL 10

#define BLUE   1
#define RED    2
#define GREEN  3
#define REPLAY 4

#define GAME_IDLE     0
#define GAME_PLAYING  1
#define GAME_CORRECT  2
#define GAME_WRONG    3
#define GAME_TIMEOUT  4
#define GAME_WIN      5

#define DEBOUNCE_MS 20


//---------------- GLOBAL VARIABLES -------------------

volatile unsigned int clock_ms = 0;

unsigned short sequence[MAX_LEVEL];

unsigned int random_seed = 0xA361;

unsigned short level;
unsigned short player_index;
unsigned short button;
unsigned short restart_game;
unsigned short game_result;

unsigned short waiting_release = 0;

unsigned int start_time;
unsigned int elapsed_time;
unsigned int time_limit;


//---------------- FUNCTION PROTOTYPES ----------------

void initialize_system();
void initialize_timer();

unsigned int get_time_ms();

void show_idle();
void show_level(unsigned short current_level);
void show_result(unsigned short result, unsigned int time_ms);

unsigned short read_button();
unsigned short wait_for_start();

void set_led(unsigned short color);
void turn_off_leds();

unsigned short random_color();

unsigned int get_time_limit(unsigned short current_level);

void display_sequence(unsigned short current_level);

void display_time(unsigned int time_ms);


//====================================================
//                    MAIN PROGRAM
//====================================================

void main() {

    initialize_system();

    show_idle();

    while(1) {

        // Wait for Start button
        wait_for_start();

        // Generate a new random seed
        random_seed = get_time_ms();
        random_seed ^= TMR2;
        random_seed ^= PORTB;
        random_seed ^= 0xA361;

        if(random_seed == 0) {
            random_seed = 0xA361;
        }

        restart_game = 0;

        // Start from Level 1
        for(level = 1; level <= MAX_LEVEL; level++) {

            // Add one new random color
            sequence[level - 1] = random_color();

            // Display current level
            show_level(level);

            // Display complete sequence
            display_sequence(level);

            // Start timing after sequence display
            start_time = get_time_ms();

            time_limit = get_time_limit(level);

            player_index = 0;

            game_result = GAME_PLAYING;

            // Wait for player's complete answer
            while(player_index < level) {

                elapsed_time = get_time_ms() - start_time;

                // Check timeout
                if(elapsed_time >= time_limit) {

                    game_result = GAME_TIMEOUT;
                    break;
                }

                // Read one button press
                button = read_button();

                if(button == 0) {
                    continue;
                }

                // Start button during game
                if(button == REPLAY) {

                    restart_game = 1;
                    break;
                }

                // Check player's answer
                if(button != sequence[player_index]) {

                    game_result = GAME_WRONG;
                    break;
                }

                // Correct color
                player_index++;
            }

            // Restart the game
            if(restart_game == 1) {
                break;
            }

            // Calculate actual elapsed time
            elapsed_time = get_time_ms() - start_time;

            // Check timeout again
            if(game_result == GAME_PLAYING &&
               elapsed_time >= time_limit) {

                game_result = GAME_TIMEOUT;
            }

            // Wrong answer
            if(game_result == GAME_WRONG) {

                show_result(GAME_WRONG, elapsed_time);

                Delay_ms(1500);

                restart_game = 1;
                break;
            }

            // Timeout
            if(game_result == GAME_TIMEOUT) {

                show_result(GAME_TIMEOUT, elapsed_time);

                Delay_ms(1500);

                restart_game = 1;
                break;
            }

            // Level completed successfully
            if(player_index == level) {

                show_result(GAME_CORRECT, elapsed_time);

                Delay_ms(1500);
            }
        }

        // Replay pressed during game
        if(restart_game == 1) {

            show_idle();
            continue;
        }

        // Completed all 10 levels
        show_result(GAME_WIN, 0);

        show_idle();
    }
}


//====================================================
//                 SYSTEM INITIALIZATION
//====================================================

void initialize_system() {

    ADCON1 = 0x0F;

    LATB = 0;
    LATC = 0;
    LATD = 0;

    TRISB = 0x1E;

    TRISC.B0 = 0;
    TRISC.B1 = 0;

    TRISD = 0x00;

    // External pull-up resistors are used
    INTCON2.RBPU = 1;

    waiting_release = 0;

    turn_off_leds();

    Delay_ms(40);

    Lcd_Init();
    Lcd_Cmd(_LCD_CURSOR_OFF);
    Lcd_Cmd(_LCD_CLEAR);

    initialize_timer();
}


//====================================================
//                  TIMER2 INITIALIZATION
//====================================================

void initialize_timer() {

    RCON.IPEN = 0;

    T2CON = 0;
    TMR2 = 0;

    // Crystal = 8 MHz
    // Instruction clock = 2 MHz
    // Timer2 prescaler = 1:4
    // PR2 = 249
    // Timer2 period = 0.5 ms
    // Postscaler = 1:2
    // Interrupt every 1 ms

    PR2 = 249;

    PIR1.TMR2IF = 0;
    PIE1.TMR2IE = 1;

    INTCON.PEIE = 1;
    INTCON.GIE = 1;

    // Correct Timer2 configuration
    T2CON = 0x0D;
}


//====================================================
//                 INTERRUPT SERVICE
//====================================================

void interrupt() {

    if(PIR1.TMR2IF) {

        PIR1.TMR2IF = 0;

        clock_ms++;
    }
}


//====================================================
//                READ CURRENT TIME
//====================================================

unsigned int get_time_ms() {

    unsigned int current_time;

    // Protect 16-bit variable from interruption
    INTCON.GIE = 0;

    current_time = clock_ms;

    INTCON.GIE = 1;

    return current_time;
}


//====================================================
//                  RANDOM COLOR
//====================================================

unsigned short random_color() {

    random_seed ^= (random_seed << 7);
    random_seed ^= (random_seed >> 9);
    random_seed ^= (random_seed << 8);

    if(random_seed == 0) {
        random_seed = 0xA361;
    }

    return (random_seed % 3) + 1;
}


//====================================================
//                  LED CONTROL
//====================================================

void turn_off_leds() {

    LATD.B0 = 0;
    LATD.B1 = 0;
    LATD.B2 = 0;
}


void set_led(unsigned short color) {

    turn_off_leds();

    if(color == BLUE) {
        LATD.B0 = 1;
    }

    else if(color == RED) {
        LATD.B1 = 1;
    }

    else if(color == GREEN) {
        LATD.B2 = 1;
    }
}


//====================================================
//                DISPLAY SEQUENCE
//====================================================

void display_sequence(unsigned short current_level) {

    unsigned short i;

    for(i = 0; i < current_level; i++) {

        set_led(sequence[i]);

        Delay_ms(500);

        turn_off_leds();

        Delay_ms(250);
    }

    turn_off_leds();

    Lcd_Cmd(_LCD_CLEAR);

    Lcd_Out(1, 1, "Repeat Sequence");
    Lcd_Out(2, 1, "Your Turn!");
}


//====================================================
//                  READ BUTTON
//====================================================

unsigned short read_button() {

    unsigned short pressed_button;

    pressed_button = 0;

    // Check if previous button is still pressed
    // without blocking the program
    if(waiting_release == 1) {

        if((PORTB & 0x1E) == 0x1E) {
            waiting_release = 0;
        }

        return 0;
    }

    // Detect button press
    if(PORTB.B1 == 0) {
        pressed_button = BLUE;
    }

    else if(PORTB.B2 == 0) {
        pressed_button = RED;
    }

    else if(PORTB.B3 == 0) {
        pressed_button = GREEN;
    }

    else if(PORTB.B4 == 0) {
        pressed_button = REPLAY;
    }

    if(pressed_button == 0) {
        return 0;
    }

    // Debounce
    Delay_ms(DEBOUNCE_MS);

    // Confirm button is still pressed
    if(pressed_button == BLUE && PORTB.B1 == 1) {
        return 0;
    }

    if(pressed_button == RED && PORTB.B2 == 1) {
        return 0;
    }

    if(pressed_button == GREEN && PORTB.B3 == 1) {
        return 0;
    }

    if(pressed_button == REPLAY && PORTB.B4 == 1) {
        return 0;
    }

    // Wait for release on next call
    waiting_release = 1;

    return pressed_button;
}


//====================================================
//                  WAIT FOR START
//====================================================

unsigned short wait_for_start() {

    unsigned short pressed;

    while(1) {

        pressed = read_button();

        if(pressed == REPLAY) {
            return 1;
        }
    }
}


//====================================================
//                  TIME LIMITS
//====================================================

unsigned int get_time_limit(unsigned short current_level) {

    if(current_level <= 3) {
        return 3000;
    }

    else if(current_level <= 6) {
        return 5000;
    }

    else if(current_level <= 9) {
        return 7000;
    }

    else {
        return 8000;
    }
}


//====================================================
//                  DISPLAY IDLE
//====================================================

void show_idle() {

    turn_off_leds();

    Lcd_Cmd(_LCD_CLEAR);

    Lcd_Out(1, 1, "Simon Memory");
    Lcd_Out(2, 1, "Press Start");
}


//====================================================
//                  DISPLAY LEVEL
//====================================================

void show_level(unsigned short current_level) {

    char level_text[7];
    char *ptr;

    Lcd_Cmd(_LCD_CLEAR);

    Lcd_Out(1, 1, "Level: ");

    IntToStr(current_level, level_text);

    ptr = level_text;

    while(*ptr == ' ') {
        ptr++;
    }

    Lcd_Out_Cp(ptr);

    Lcd_Out(2, 1, "Watch LEDs!");

    Delay_ms(1000);
}


//====================================================
//                  DISPLAY TIME
//====================================================

void display_time(unsigned int time_ms) {

    unsigned short seconds;
    unsigned short hundredths;

    char number_text[7];
    char *ptr;

    seconds = time_ms / 1000;
    hundredths = (time_ms % 1000) / 10;

    Lcd_Out(2, 1, "Time: ");

    IntToStr(seconds, number_text);

    ptr = number_text;

    while(*ptr == ' ') {
        ptr++;
    }

    Lcd_Out_Cp(ptr);

    Lcd_Out_Cp(".");

    if(hundredths < 10) {
        Lcd_Out_Cp("0");
    }

    IntToStr(hundredths, number_text);

    ptr = number_text;

    while(*ptr == ' ') {
        ptr++;
    }

    Lcd_Out_Cp(ptr);

    Lcd_Out_Cp(" s");
}


//====================================================
//                  DISPLAY RESULTS
//====================================================

void show_result(unsigned short result, unsigned int time_ms) {

    Lcd_Cmd(_LCD_CLEAR);

    turn_off_leds();

    if(result == GAME_CORRECT) {

        Lcd_Out(1, 1, "Correct!");
        display_time(time_ms);
    }

    else if(result == GAME_WRONG) {

        Lcd_Out(1, 1, "WRONG!");
        display_time(time_ms);
    }

    else if(result == GAME_TIMEOUT) {

        Lcd_Out(1, 1, "TIME OUT!");
        display_time(time_ms);
    }

    else if(result == GAME_WIN) {

        Lcd_Out(1, 1, "YOU WIN!");
        Lcd_Out(2, 1, "All 10 Levels");
    }
}
