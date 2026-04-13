# **🌱 Projeto 2 — Estação de Monitoramento Ambiental para Plantas Medicinais**

## **1\. Descrição do Projeto**

Este projeto implementa uma **estação embarcada de monitoramento ambiental** voltada ao cultivo de plantas medicinais, utilizando a plataforma **STM32F411 (BlackPill) acoplada à BitDogLab v7**.

O sistema realiza medições de:

* 🌡️ Temperatura  
* 💧 Umidade  
* ☀️ Luminosidade

Os dados são processados pelo microcontrolador e exibidos em um **display OLED**. Quando limites críticos são ultrapassados, o sistema gera **alertas visuais (LED RGB)** e **sonoros (buzzer)**.

---

# **⚙️ 2\. Funcionalidades**

* Leitura periódica de temperatura e umidade via sensor digital I2C (AHT20)  
* Leitura de luminosidade via LDR (ADC 12 bits)  
* Interface gráfica no OLED com duas telas (monitoramento e limites)  
* Sistema de alarmes com prioridade de resposta  
* Controle de LED RGB por PWM  
* Geração de alerta sonoro via buzzer (PWM)  
* Silenciamento do buzzer via botão

---

# **🧩 3\. Arquitetura do Sistema**

## **🧠 Princípio Arquitetural**

Todos os periféricos se comunicam exclusivamente com o microcontrolador (**STM32F411**), que atua como elemento central.

✔️ Não há comunicação direta entre periféricos  
✔️ Toda lógica passa pela CPU

### **Fluxo de comunicação**

```
Sensores → STM32 → Processamento → STM32 → Atuadores/Display
```

## 📊 Diagrama de Blocos

![Diagrama de Blocos](docs/diagrama_blocos.png)

---

# **🔌 4\. Hardware Utilizado**

## **On-board (BitDogLab v7)**

* Display OLED SSD1306 (I2C)  
* LED RGB (PWM via TIM2/TIM3)  
* Buzzer (PWM via TIM2)  
* Botões (EXTI)

## **Off-board**

* Sensor de temperatura/umidade AHT20 (I2C)  
* Sensor LDR \+ resistor (divisor de tensão)

---

# **🔄 5\. Especificação de Amostragem**

## **📈 Taxas reais (baseadas no firmware)**

A aquisição de dados é **temporizada por interrupção do Timer 9 (TIM9)**:

* Frequência de amostragem global: **2 Hz (a cada 500 ms)**

A cada interrupção:

* Leitura do ADC (luminosidade)  
* Leitura do sensor AHT20 (I2C)  
* Atualização do sistema

✔️ Implementação determinística baseada em timer  
✔️ Evita polling contínuo descontrolado

---

# **📐 6\. Processamento de Sinais**

## **🌡️ Temperatura e Umidade**

* Sensor: **AHT20**  
* Interface: **I2C3 (100 kHz)**  
* Leitura direta via driver (`AHT20_Measure`)

## **☀️ Luminosidade (LDR)**

### **Aquisição**

* ADC1 configurado em:  
  * Resolução: **12 bits (0–4095)**  
  * Modo: **scan de 3 canais**  
  * Leitura via polling

### **Conversão para percentual**

```
Lum (%) = (ADC / 4095) × 100
```

✔️ Implementação simples e determinística  
⚠️ Não há linearização nem calibração do LDR

---

# **🚨 7\. Sistema de Alarmes**

## **Critérios de disparo**

O sistema verifica, a cada ciclo de 500 ms:

* Temperatura fora de \[Tmin, Tmax\]  
* Umidade fora de \[Hmin, Hmax\]  
* Luminosidade fora de \[Lmin, Lmax\]

## **Ações de alarme**

Quando ativo:

* LED vermelho acionado (PWM)  
* Buzzer ativado (PWM)  
* LED verde desligado

Quando normal:

* LED verde ligado  
* LED vermelho desligado  
* Buzzer desligado

## **Controle adicional**

* Botão A: silencia imediatamente o buzzer

---

# **🧠 8\. Arquitetura de Software**

## **Modelo híbrido**

* **Super Loop** controlado por flags  
* **Interrupções (ISR)** para temporização e eventos externos

## **Elementos principais**

* `flag_leitura`: setada pelo TIM9 a cada 500 ms  
* `flag_alarme`: indica estado do sistema

## **Fluxo de execução**

```
INTERRUPÇÃO (TIM9):
  flag_leitura = 1

LOOP PRINCIPAL:
  if flag_leitura:
    Ler ADC
    Ler AHT20
    Processar dados
    Verificar limites
    Atualizar atuadores
    Atualizar display
```

✔️ Separação clara entre tempo (ISR) e processamento (loop)

---

# **📚 9\. Bibliotecas e Dependências**

## **Firmware**

* STM32Cube HAL (STM32CubeIDE v2.0.0)

## **Drivers utilizados**

* `ssd1306` — driver de display OLED  
* `aht20` — driver do sensor I2C

## **Ferramentas**

* STM32CubeIDE v2.0.0  
* STM32CubeMX  
* KiCad v7+  
* Doxygen

---

# **📖 10\. Referências e Propriedade Intelectual**

* STMicroelectronics — HAL Drivers (UM1725)  
* Datasheet STM32F411  
* Documentação AHT20  
* Implementações open-source do SSD1306  
* Documentação BitDogLab v7

---

# **🧪 11\. Testes de Validação**

* Teste de interrupção do TIM9  
* Teste de leitura ADC (LDR)  
* Teste de comunicação I2C (AHT20)  
* Teste de PWM (LED e buzzer)  
* Teste de lógica de alarmes  
* Teste de integração completa

---

# **⚠️ 12\. Limitações**

* LDR apresenta resposta não linear  
* Ausência de calibração absoluta dos sensores  
* Dependência de condições ambientais

---

# **👨‍💻 13\. Autores**

Ícaro Freitas  
Ana Beatriz Yoshida

Disciplina: EA801 — Sistemas Embarcados  
FEEC — UNICAMP  
2026/1

---

