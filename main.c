#include <stdio.h>
#include "pico/stdlib.h"
#include "lib/ssd1306.h"
#include "lib/font.h"
#include "mfrc522.h"

#define I2C_PORT i2c1
#define I2C_SDA 14
#define I2C_SCL 15
#define endereco 0x3C

#define LED_AZUL 12
#define LED_VERDE 11
#define LED_VERMELHO 13

// === BIBLIOTECAS DA PASTA LIB ===
#include "hcSR04.h" 
#include "sg90.h"

// === DEFINIÇÕES DE PINOS ===
#define TRIGGER 4 // Pino trigger do sensor ultrassônico
#define ECHO 9 // Pino echo do sensor ultrassônico

// == BIBLIOTECAS PARA O DISPLAY LED ==
#include "matriz.h"



// ========================================================================
// PROTÓTIPOS DAS FUNÇÕES
// ========================================================================
void setup();

int main() {
    setup();
    
    // Inicializa MFRC522
    MFRC522Ptr_t mfrc = MFRC522_Init();
    PCD_Init(mfrc, spi0);
    PCD_AntennaOn(mfrc); // Liga antena
    sleep_ms(500);

    // Inicializa display
    i2c_init(I2C_PORT, 400 * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);
    ssd1306_t ssd;
    ssd1306_init(&ssd, WIDTH, HEIGHT, false, endereco, I2C_PORT);
    ssd1306_config(&ssd);
    ssd1306_fill(&ssd, false);
    ssd1306_send_data(&ssd);

    char uid_str[24]; // Buffer para UID formatado
    bool cor = true;
    uint64_t distance;
    while (1) {
        set_angle(NOVENTA_GRAUS); // Fecha a cancela
        matriz_atualizar_cor(0, 0, 0, 0);

                // Desliga LEDs antes de ler novo cartão
        gpio_put(LED_AZUL, 0);
        gpio_put(LED_VERDE, 0);
        gpio_put(LED_VERMELHO, 0);

        printf("Waiting for card...\n");
        ssd1306_fill(&ssd, !cor);                  // Limpa o display
        ssd1306_rect(&ssd, 3, 3, 122, 60, cor, !cor);      // Desenha um retângulo
        ssd1306_line(&ssd, 3, 25, 123, 25, cor);           // Desenha uma linha
        ssd1306_line(&ssd, 3, 37, 123, 37, cor);           // Desenha uma linha
        ssd1306_draw_string(&ssd, "CEPEDI   TIC37", 8, 6); // Desenha uma string
        ssd1306_draw_string(&ssd, "EMBARCATECH", 20, 16);  // Desenha uma string
        ssd1306_draw_string(&ssd, "RFID RC522", 10, 28);   // Desenha uma string
        ssd1306_draw_string(&ssd, "Aproxime o", 8, 41);    // Desenha uma string
        ssd1306_draw_string(&ssd, "  CARTAO", 8, 52);      // Desenha uma string
        ssd1306_send_data(&ssd);

        while (!PICC_IsNewCardPresent(mfrc))
        {
            distance = getCm(TRIGGER, ECHO);
            printf("%llu\n", distance);
            sleep_ms(500);
        }

        printf("Card detected! Trying to read UID...\n");

        if (PICC_ReadCardSerial(mfrc))
        {
            // Formata UID em string "XX XX XX XX ..."
            int offset = 0;
            for (int i = 0; i < mfrc->uid.size; i++)
            {
                offset += sprintf(&uid_str[offset], "%02X ", mfrc->uid.uidByte[i]);
            }
            printf("UID: %s\n", uid_str);

            ssd1306_draw_string(&ssd, "UID:       ", 8, 41); // Desenha uma string
            ssd1306_draw_string(&ssd, uid_str, 8, 52);  // Desenha uma string
            ssd1306_send_data(&ssd);                     // Atualiza o display      

            // Verifica UID para acionar LEDs
            if (mfrc->uid.size == 4) // Certifica-se que tem 4 bytes no UID
            {
                // Cartão UID 00 FC 95 7C liga LED azul GPIO12
                if (mfrc->uid.uidByte[0] == 0xBA &&
                    mfrc->uid.uidByte[1] == 0xBB &&
                    mfrc->uid.uidByte[2] == 0x85 &&
                    mfrc->uid.uidByte[3] == 0x24)
                {
                    gpio_put(LED_AZUL, 1);
                }
                // Cartão UID C0 33 C3 80 liga LED verde GPIO13
                else if (mfrc->uid.uidByte[0] == 0xF0 &&
                         mfrc->uid.uidByte[1] == 0x4C &&
                         mfrc->uid.uidByte[2] == 0x4F &&
                         mfrc->uid.uidByte[3] == 0xD3)
                {
                    gpio_put(LED_VERDE, 1);
                    set_angle(CENTO_OITENTA_GRAUS); // Abre a cancela
                    matriz_atualizar_cor(0, 255, 0, 0.2);
                    sleep_ms(2000);


                }
                else
                {
                    gpio_put(LED_VERMELHO, 1);
                    ssd1306_draw_string(&ssd, "Acesso Negado", 8, 41); // Desenha uma string
                    ssd1306_send_data(&ssd);                     // Atualiza o display  
                }
            }
        }
        else
        {
            printf("Failed to read UID\n");
            ssd1306_draw_string(&ssd, "Falha na", 8, 41);  // Desenha uma string
            ssd1306_draw_string(&ssd, " Leitura", 8, 52);   // Desenha uma string
            ssd1306_send_data(&ssd);
        }

        sleep_ms(2000);
    }
}


// ========================================================================
// FUNÇÕES DE INICIALIZAÇÃO
// ========================================================================
/**
 * @brief Inicializa todos os periféricos e sensores do sistema
 */
void setup() {
    stdio_init_all();

    // Configura os pinos dos LEDs como saída e desligados inicialmente
    gpio_init(LED_AZUL);
    gpio_set_dir(LED_AZUL, GPIO_OUT);
    gpio_put(LED_AZUL, 0);

    gpio_init(LED_VERDE);
    gpio_set_dir(LED_VERDE, GPIO_OUT);
    gpio_put(LED_VERDE, 0);

    gpio_init(LED_VERMELHO);
    gpio_set_dir(LED_VERMELHO, GPIO_OUT);
    gpio_put(LED_VERMELHO, 0);

    init_matriz();
    setupUltrasonicPins(TRIGGER, ECHO);
    setup_SG90();
}
