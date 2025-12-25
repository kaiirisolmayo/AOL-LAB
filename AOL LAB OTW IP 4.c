#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>

#define SCOREBOARD_FILE "scoreboard.txt"
/* Catatan penting:
   Cara permainan game Wordel (Wordle parody version) :
   1. Moderator memasukkan kata dengan 5 huruf saja
   2. Kata tersebut tidak boleh berunsur spesial karakter, contoh : +, -, !, @, #, $, %, dan lainnya
   3. Setelah moderator memasukkan kata, user diberi sebanyak 5 percobaan untuk menebak katanya
   4. User dapat membaca peraturan sesuai yang sudah diberikan oleh kami ketika game berlangsung
   5. Jika user menebak kata dibawah 2 menit, maka user akan masuk ke dalam leaderboard.
   6. Jika userboard ingin di reset, maka dapat di reset di awal permainan.
*/

// Variabel universal
const int wordLength = 5; // Panjang huruf
const int maxTries = 5;   // Maksimum percobaan hanya bisa 5
const int maxTime = 120;  // Waktu maksimal dalam 120 detik atau 2 menit
volatile int timeUp = 0;  // Waktu habis

// Deklarasi fungsi untuk kemudahan dalam membaca
void displayMenu();
void playGame();
void saveToScoreboard(const char *name, int score, int timeTaken);
void displayScoreboard();
void resetScoreboard();
void mainMenu();
void *countdownTimer(void *arg);
void getModeratorWord(char *word);

void displayScoreboard() { // Fungsi untuk membuka scoreboard atau rekor
    FILE *file = fopen(SCOREBOARD_FILE, "r");
    if (file == NULL) {
    	// Jika tidak terdapat file, maka akan error
        printf("Error: Cannot open scoreboard file.\n");
        return;
    }

    printf("\n===== Scoreboard =====\n");
    char name[50];
    int score, timeTaken;
    while (fscanf(file, "%49[^,],%d,%d\n", name, &score, &timeTaken) != EOF) {
    	// Mengecek rekor menebak pemain sebelumnya 
        printf("Name: %s | Score: %d | Time: %d seconds\n", name, score, timeTaken);
    }
    fclose(file);
}

void *countdownTimer(void *arg) {
    int *remainingTime = (int *)arg;
    while (*remainingTime > 0) {
        sleep(1); // Menunggu 1 second
        (*remainingTime)--;
    }
    timeUp = 1; // Waktu habis
    return NULL;
}

int contains(const char *str, char ch) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == ch) {
            return 1; // Return true jika karakter atau huruf ketemu
        }
    }
    return 0; // Return false jika tidak terdapat karakter atau huruf
}

void checkGuess(const char *word, const char *guess, char *reply, char *excluded) {
	// Fungsi ini digunakan untuk mengecek tebakan kata oleh pengguna (user)
    int used[wordLength];
    for (int i = 0; i < wordLength; i++) {
        used[i] = 0;
    }

    for (int i = 0; i < wordLength; i++) {
        if (guess[i] == word[i]) {
            reply[i] = '*'; // Posisi sudah benar
            used[i] = 1;    // Ditandai sebagai sudah digunakan
        } else {
            reply[i] = ' '; // Posisi salah
        }
    }

    for (int i = 0; i < wordLength; i++) {
        if (reply[i] == ' ') {
            for (int j = 0; j < wordLength; j++) {
                if (!used[j] && guess[i] == word[j]) {
                    reply[i] = '?'; // Huruf benar, salah penempatan
                    used[j] = 1;    // Ditandai sebagai sudah digunakan
                    break;
                }
            }
        }
    }

    int excludeIndex = strlen(excluded);
    for (int i = 0; i < wordLength; i++) {
        if (reply[i] == ' ' && !contains(excluded, guess[i])) {
            excluded[excludeIndex++] = guess[i];
            excluded[excludeIndex] = '\0';
        }
    }
}

void outputReply(const char *reply) { // Fungsi untuk menghasilkan penanda atau tips bahwa kata tersebut sudah benar/salah
    for (int i = 0; i < wordLength; i++) {
        printf(reply[i] == '*' ? "[*]" : (reply[i] == '?' ? "[?]" : "[ ]"));
    }
    puts("\n");
}

void displayExcluded(const char *excluded) { // Fungsi untuk menampilkan huruf yang tidak terpakai
    if (strlen(excluded) > 0) {
        printf(" Wrong letters: ");
        for (int i = 0; i < strlen(excluded); i++) {
            printf("%c ", excluded[i]);
        }
        printf("\n");
    }
}

void displayMenu() { // Menu utama dalam permainan Wordel bagi pengguna atau penebak
    puts("\t=========================");
    puts("\t ** Welcome to Wordel **");
    puts("\t=========================\n");
    puts(" RULES:\n");
    puts(" 1. Guess the 5-letter word.");
    puts(" 2. * = Correct letter and position.");
    puts(" 3. ? = Correct letter, wrong position.");
    puts(" 4. [ ] = Incorrect letter.");
    puts(" 5. Maximum time is 2 minutes.");
    puts(" 6. Use lowercase letters only!\n");
    puts("=========================\n");
}

void saveToScoreboard(const char *name, int score, int timeTaken) { 
	//Setelah permainan selesai, maka nama user beserta waktu penyelesaiannya akan dicantumkan ke dalam sebuah file
    FILE *file = fopen(SCOREBOARD_FILE, "a");
    if (file == NULL) {
        printf("Error: Cannot open scoreboard file.\n");
        return;
    }
    fprintf(file, "%s,%d,%d\n", name, score, timeTaken); // Format untuk rekor sebuah pengguna dalam menebak kata
    fclose(file);
}

void resetScoreboard() { // Fungsi untuk me-reset scoreboard/leaderboard
    FILE *file = fopen(SCOREBOARD_FILE, "w"); 
    if (file != NULL) {
        fclose(file);
        printf("Scoreboard has been reset!\n");
    } else {
        printf("Error: Cannot reset the scoreboard.\n");
    }
}

void getModeratorWord(char *word) { // Fungsi untuk moderator mengisi kata yang ingin ditebak oleh pengguna
    int valid = 0;
    while (!valid) {
        printf("For moderator, enter the word \n(5 letters, no special characters and no numbers, lowercase only): ");
        fgets(word, wordLength + 2, stdin); // Membaca input dari moderator hingga terdapat newline ( \n )
        word[strcspn(word, "\n")] = '\0'; // Menghitung jumlah karakter dari string word

        valid = 1;
        if (strlen(word) != wordLength) {
            printf("\nThe word must be exactly %d letters.\n\n", wordLength);
            valid = 0;
        }
        for (int i = 0; i < wordLength && valid; i++) {
            if (!islower(word[i]) || !isalpha(word[i])) { // Mengecek jika kata tersebut terdapat spesial karakter dan huruf kecil
                printf("\nThe word can only contain lowercase letters and no special characters!\n");
                valid = 0;
            }
        }
    }
    system("cls"); // Memakai "cls" untuk clear output yang sudah dihasilkan sebelumnya
}

void playGame() {
    char word[wordLength + 1];
    getModeratorWord(word);

    char guess[wordLength + 1];
    char reply[wordLength + 1];
    char excluded[26] = "";
    char playerName[50];
    int attempts;
    int remainingTime = maxTime;
    time_t startTime;
    pthread_t timerThread;

    displayMenu();
    printf(" Enter your name: "); // Memasukkan nama user untuk dicantumkan ke dalam scoreboard jika menang
    fgets(playerName, sizeof(playerName), stdin);
    playerName[strcspn(playerName, "\n")] = '\0';

    startTime = time(NULL);
    printf("\n You have %d attempts and %d seconds. Let's start, %s!\n", maxTries, maxTime, playerName);

    pthread_create(&timerThread, NULL, countdownTimer, &remainingTime); // Untuk membuat thread atau pustaka baru

    for (attempts = 1; attempts <= maxTries; attempts++) {
        if (timeUp) {
            printf("Time's up! You reached the maximum time of %d seconds.\n", maxTime);
            pthread_cancel(timerThread); // Untuk menghentikan sebuah thread
            return;
        }

        printf(" Time remaining: %d seconds\n", remainingTime);
        printf("\n Attempt %d: ", attempts);
        fgets(guess, sizeof(guess), stdin);
        puts(" ");
        guess[strcspn(guess, "\n")] = '\0';

        if (strlen(guess) != wordLength) {
            printf(" Enter exactly %d letters.\n", wordLength);
            attempts--;
            continue;
        }

        checkGuess(word, guess, reply, excluded); 
        printf(" Reply: ");
        outputReply(reply);
        displayExcluded(excluded);

        if (strcmp(guess, word) == 0) {
            int score = (maxTries - attempts + 1) * 20;
            int timeTaken = (int)difftime(time(NULL), startTime); // Untuk menghitung perbedaan waktu dari mulai game
            printf("Congratulations! You guessed the word '%s' with %d attempts remaining! Your score is %d, and time taken is %d seconds.\n", word, maxTries - attempts, score, timeTaken);
            saveToScoreboard(playerName, score, timeTaken);
            pthread_cancel(timerThread);
            return;
        }
    }
    printf("Sorry, you've used all attempts. The correct word was '%s'.\n", word);
    pthread_cancel(timerThread);
}

void mainMenu() { // Menu utama ketika memasuki game dimana hanya terdapat 2 orang
    int choice;
    do {
        puts("\n===== MAIN MENU =====");
        puts(" 1. Play");
        puts(" 2. Scoreboard");
        puts(" 3. Reset Scoreboard");
        puts(" 4. Exit");
        printf("\nYour choice: ");
        scanf("%d", &choice);
        getchar();

        switch (choice) {
            case 1:
                timeUp = 0;
                playGame();
                break;
            case 2:
                displayScoreboard();
                break;
            case 3:
                resetScoreboard();
                break;
            case 4:
                puts("Exiting the game. See you next time!");
                break;
            default:
                puts("Invalid choice! Please try again.");
        }
    } while (choice != 4);
}

int main() {
    mainMenu();
    return 0;
}
