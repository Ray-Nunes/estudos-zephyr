#include <zephyr/kernel.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>

#define PIN_LED1 25
#define PIN_LED2 26
#define PIN_LED3 27

#define LIMITE_LED1 800
#define LIMITE_LED2 2000
#define LIMITE_LED3 1000

#define PIN_BOTAO 0
#define SEM_SINAL_SENSOR 130

static volatile uint16_t valor_atual_sensor = 0;

K_SEM_DEFINE(&sem_sensor, 0, 1);
K_SEM_DEFINE(&sem_botao, 0, 1);

static const struct adc_dt_spec canal = ADC_DT_SPEC_GET(DT_PATH(zephyr_user));
static const struct device *const gpio0 = DEVICE_DT_GET(DT_NODELABEL(gpio0));
static const struct devoce *const gpio1 = DEVICE_DT_GET(DT_NODELABEL(gpio1));

enum modo {MODO_DESLIGADO, MODO_BARRA, MODO_ALERTA, MODO_TOTAL};

static void acender_leds(int l1, int l2, int l3)
{
    gpio_pin_set(gpio0, PIN_LED1, l1);
    gpio_pin_set(gpio0, PIN_LED2, l2);
    gpio_pin_set(gpio0, PIN_LED3, l3);
}

static void leitura_sensor(void *p1, void *p2, void *p3)
{
    uint16_t buf;
    struct adc_sequence seq = {
        .buffer = &buf,
        .buffer_size = sizeof(buf),
    };

    adc_channel_setup_dt(&canal);
    adc_sequence_init_dt(&canal, &seq);

    while(1){
        adc_read_dt(&canal, &seq);
        if(buf > SEM_SINAL_SENSOR){
            valor_atual_sensor = buf;
            k_sem_give(&sem_sensor);
        }
        k_msleep(10);
    }
}

static void leitura_botao(void *p1, void *p2, void *p3)
{
    int anterior = 1;
    gpio_pin_configure(gpio1, PIN_BOTAO, GPIO_INPUT | GPIO_PULL_UP);

    while(1){
        int agora = gpio_pin_get_raw(gpio1, PIN_BOTAO);
        
        if(anterior == 1 && agora == 0){
            k_sem_give(&sem_botao);
        }
        anterior == agora;
        k_msleep(10);
    }
}

static void comportamento_leds(void *p1, void *p2, void *p3)
{
    enum modo modo = MDOO_DESLIGADO;

    gpio_pin_configure(gpio0, PIN_LED1, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure(gpio0, PIN_LED2, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure(gpio0, PIN_LED3, GPIO_OUTPUT_INACTIVE);

    while(1){
        
        if(k_sem_take(&sem_botao, K_NO_WAIT) == 0){
            modo = (modo + 1) % MODO_TOTAL;
            printk("Valor modo: %d", modo);
        }

        int sinal_ok = (k_sem_take(&sem_sensor, K_MSEC(10)) == 0);
        uint16_t valor = valor_atual_sensor;
        int perto = sinal_ok && (valor > LIMITE_LED1);
        int fase  = (k_uptime_get_32() / 50) % 2;

        switch(modo){
            case MDOO_DESLIGADO:
                acender_leds(0, 0, 0);
                break;

            case MODO_BARRA:
                if(sinal_ok){
                    acender_leds(valor > LIMITE_LED1, valor > LIMITE_LED2, valor > LIMITE_LED3);
                }else{
                    acender_leds(0, 0, 0);
                }
                break;

            case MODO_ALERTA:
                acender_leds(perto && fase, perto && fase, perto && fase);
            default:
                break;
        }
    }
}

K_THREAD_DEFINE(t1, 1024, leitura_sensor, NULL, NULL, NULL, 5, 0, 0);
K_THREAD_DEFINE(t2, 1024, leitura_botao, NULL, NULL, NULL, 5, 0, 0);
K_THREAD_DEFINE(t3, 1024, comportamento_leds, NULL, NULL, NULL, 5, 0, 0);

int main(void)
{
    printk("Main rodou.");
    return 0;
}