// /* i2c.c - I2C1 driver implementation
//  * 
//  * Learning concepts:
//  * - GPIO alternate functions for I2C
//  * - I2C state machine and flags
//  * - Open-drain configuration
//  * - Clock stretching
//  * - ACK/NACK generation
//  */

// #include "stm32f411xe.h"
// #include "i2c.h"

// /* I2C1_Init()
//  * 
//  * Configures I2C1 peripheral for Standard Mode (100 kHz)
//  * 
//  * Steps:
//  * 1. Enable clocks for GPIOB and I2C1
//  * 2. Configure PB8/PB9 as I2C alternate function
//  * 3. Configure I2C timing parameters
//  * 4. Enable I2C peripheral
//  */
// void I2C1_Init(uint32_t speed)
// {
//     /* Step 1: Enable peripheral clocks */
//     RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;    // Enable GPIOB clock
//     RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;     // Enable I2C1 clock
    
//      // CRITICAL: Reset I2C peripheral completely
//     // This clears any stuck states from previous attempts
//     RCC->APB1RSTR |= RCC_APB1RSTR_I2C1RST;  // Assert reset
//     for(volatile uint32_t i = 0; i < 1000; i++);  // Wait
//     RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST; // Release reset
//     for(volatile uint32_t i = 0; i < 1000; i++);  // Wait for reset to complete

//     /* Step 2: Configure GPIO pins for I2C
//      * 
//      * PB8 = I2C1_SCL, PB9 = I2C1_SDA (both AF4)

//      *  // Configure GPIO pins for I2C
//     // PB8 = I2C1_SCL, PB9 = I2C1_SDA

//      * I2C requires:
//      * - Alternate function mode
//      * - Open-drain output (critical for I2C!)
//      * - Pull-up (though external pull-ups are also needed)
//      * - High speed for signal integrity
//      */
    
//     // PB8 (SCL) configuration
//     GPIOB->MODER &= ~(0x3 << (8 * 2));      // Clear mode bits
//     GPIOB->MODER |= (0x2 << (8 * 2));       // Alternate function mode (10)
    
//     GPIOB->OTYPER |= (1 << 8);              // Open-drain output (CRITICAL!)
    
//     GPIOB->OSPEEDR |= (0x3 << (8 * 2));     // Very high speed
    
//     GPIOB->PUPDR &= ~(0x3 << (8 * 2));      // Clear pull-up/down bits
//     GPIOB->PUPDR |= (0x1 << (8 * 2));       // Pull-up
    
//     GPIOB->AFR[1] &= ~(0xF << (0 * 4));     // Clear AF bits (PB8 is in AFR[1])
//     GPIOB->AFR[1] |= (4 << (0 * 4));        // AF4 = I2C1
    
//     // PB9 (SDA) configuration
//     GPIOB->MODER &= ~(0x3 << (9 * 2));      // Clear mode bits
//     GPIOB->MODER |= (0x2 << (9 * 2));       // Alternate function mode
    
//     GPIOB->OTYPER |= (1 << 9);              // Open-drain output (CRITICAL!)
    
//     GPIOB->OSPEEDR |= (0x3 << (9 * 2));     // Very high speed
    
//     GPIOB->PUPDR &= ~(0x3 << (9 * 2));      // Clear pull-up/down bits
//     GPIOB->PUPDR |= (0x1 << (9 * 2));       // Pull-up
    
//     GPIOB->AFR[1] &= ~(0xF << (1 * 4));     // Clear AF bits
//     GPIOB->AFR[1] |= (4 << (1 * 4));        // AF4 = I2C1
    
    
//     /* Step 3: Reset I2C1 peripheral to known state */
//     RCC->APB1RSTR |= RCC_APB1RSTR_I2C1RST;  // Set reset bit
//     RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST; // Clear reset bit
    
    
//     /* Step 4: Configure I2C timing
//      * 
//      * I2C peripheral needs to know the APB1 frequency to generate correct timing
//      * APB1 = 50 MHz from our clock configuration
//      */
    
//     // Disable I2C before configuration
//     I2C1->CR1 &= ~I2C_CR1_PE;
    
//     // Set APB1 frequency in MHz (CR2 FREQ bits [5:0])
//     // APB1 = 50 MHz, so FREQ = 50
//     I2C1->CR2 &= ~I2C_CR2_FREQ;             // Clear FREQ bits
//     I2C1->CR2 |= 50;                        // Set FREQ = 50 MHz
    
    
//     /* Step 5: Configure I2C Clock Control Register (CCR)
//      * 
//      * For Standard Mode (100 kHz):
//      * T_high = T_low = CCR × T_PCLK1
//      * T_scl = 2 × CCR × T_PCLK1
//      * 
//      * CCR = T_scl / (2 × T_PCLK1)
//      * CCR = F_PCLK1 / (2 × F_scl)
//      * CCR = 50,000,000 / (2 × 100,000) = 250
//      */
    
//     I2C1->CCR = 0;                          // Clear CCR
    
//     if(speed <= 100000) {
//         // Standard Mode (100 kHz)
//         uint16_t ccr_value = 50000000 / (2 * speed);
//         I2C1->CCR |= ccr_value;             // Set CCR value
//         // F/S bit = 0 for Standard Mode (default)
        
//         // Rise time configuration
//         // For Standard Mode: T_rise(max) = 1000 ns
//         // TRISE = (T_rise / T_PCLK1) + 1
//         // TRISE = (1000ns / 20ns) + 1 = 51
//         I2C1->TRISE = 51;
        
//     } else {
//         // Fast Mode (400 kHz)
//         // Duty cycle = 2 (T_low/T_high = 2)
//         uint16_t ccr_value = 50000000 / (3 * speed);
//         I2C1->CCR |= ccr_value;
//         I2C1->CCR |= I2C_CCR_FS;            // Fast mode
//         I2C1->CCR |= I2C_CCR_DUTY;          // Duty = 16/9
        
//         // Rise time for Fast Mode: T_rise(max) = 300 ns
//         // TRISE = (300ns / 20ns) + 1 = 16
//         I2C1->TRISE = 16;
//     }
    
    
//     /* Step 6: Enable I2C peripheral */
//     I2C1->CR1 |= I2C_CR1_PE;                // Peripheral enable
// }


// /* I2C1_Start()
//  * 
//  * Generates START condition on the bus
//  * 
//  * START condition:
//  * - SDA goes LOW while SCL is HIGH
//  * - Puts bus in busy state
//  * - Must wait for SB (Start Bit) flag in SR1
//  */
// void I2C1_Start(void)
// {
//     /* Generate START condition
//      * Setting START bit initiates:
//      * 1. Wait for bus to be free
//      * 2. Generate START condition (SDA falls while SCL high)
//      * 3. Set SB flag when START is sent
//      */
//     I2C1->CR1 |= I2C_CR1_START;
    
//     /* Wait for SB (Start Bit) flag
//      * SB=1 means START condition has been generated
//      * 
//      * Reading SR1 followed by writing DR clears this flag
//      */
//     while(!(I2C1->SR1 & I2C_SR1_SB));
// }


// /* I2C1_Stop()
//  * 
//  * Generates STOP condition on the bus
//  * 
//  * STOP condition:
//  * - SDA goes HIGH while SCL is HIGH
//  * - Releases bus back to idle state
//  */
// void I2C1_Stop(void)
// {
//     /* Generate STOP condition
//      * Setting STOP bit initiates:
//      * 1. Wait for current byte to finish
//      * 2. Generate STOP condition (SDA rises while SCL high)
//      * 3. Release bus
//      */
//     I2C1->CR1 |= I2C_CR1_STOP;
// }


// /* I2C1_WriteAddress()
//  * 
//  * Sends 7-bit address + R/W bit
//  * 
//  * Address byte format:
//  * [A6 A5 A4 A3 A2 A1 A0 R/W]
//  * 
//  * After sending address, must wait for ADDR flag
//  */
// void I2C1_WriteAddress(uint8_t address, uint8_t direction)
// {
//     /* Send address byte
//      * Shift 7-bit address left by 1, add R/W bit
//      * 
//      * Example: Address 0x18, Write
//      * Result: 0x30 = 0011 0000
//      *         [0x18 << 1] | 0
//      */
//     I2C1->DR = (address << 1) | direction;
    
//     /* Wait for ADDR (Address Sent) flag
//      * ADDR=1 means:
//      * - Address was sent
//      * - ACK was received from slave
//      * 
//      * If no ACK, this will timeout (need error handling in production code)
//      */
//     while(!(I2C1->SR1 & I2C_SR1_ADDR));
    
//     /* Clear ADDR flag by reading SR1 followed by SR2
//      * This is the documented sequence in the reference manual
//      * 
//      * Why? Hardware quirk - this specific sequence clears ADDR flag
//      */
//     (void)I2C1->SR1;  // Read SR1
//     (void)I2C1->SR2;  // Read SR2
// }


// /* I2C1_Write()
//  * 
//  * Writes a single data byte to the bus
//  * 
//  * Process:
//  * 1. Wait for TXE (Transmit Empty) flag
//  * 2. Write data to DR
//  * 3. Wait for BTF (Byte Transfer Finished) flag
//  */
// void I2C1_Write(uint8_t data)
// {
//     /* Wait for TXE (Transmit Data Register Empty)
//      * TXE=1 means DR is empty and ready for new data
//      * 
//      * If TXE=0, previous byte is still being shifted out
//      */
//     while(!(I2C1->SR1 & I2C_SR1_TXE));
    
//     /* Write data to Data Register
//      * Hardware will:
//      * 1. Shift this byte out on SDA
//      * 2. Wait for ACK from slave
//      * 3. Set BTF when complete
//      */
//     I2C1->DR = data;
    
//     /* Wait for BTF (Byte Transfer Finished)
//      * BTF=1 means:
//      * - Byte was sent
//      * - ACK was received
//      * - Shift register and DR are both empty
//      * 
//      * This ensures byte is completely transmitted before proceeding
//      */
//     while(!(I2C1->SR1 & I2C_SR1_BTF));
// }


// /* I2C1_Read()
//  * 
//  * Reads a single data byte from the bus
//  * 
//  * Parameters:
//  *   ack - 1 to send ACK (more data coming)
//  *         0 to send NACK (last byte, will STOP)
//  * 
//  * Process:
//  * 1. Configure ACK/NACK for AFTER this byte
//  * 2. Wait for RXNE (Receive Not Empty) flag
//  * 3. Read data from DR
//  */
// uint8_t I2C1_Read(uint8_t ack)
// {
//     uint8_t data;
    
//     /* Configure ACK/NACK for the byte we're about to receive
//      * 
//      * Important: ACK must be configured BEFORE the byte is received
//      * - ACK=1: Master will ACK, telling slave to send more
//      * - ACK=0: Master will NACK, telling slave this is the last byte
//      */
//     if(ack) {
//         I2C1->CR1 |= I2C_CR1_ACK;           // Enable ACK
//     } else {
//         I2C1->CR1 &= ~I2C_CR1_ACK;          // Disable ACK (NACK will be sent)
//     }
    
//     /* Wait for RXNE (Receive Data Register Not Empty)
//      * RXNE=1 means a byte has been received and is ready in DR
//      */
//     while(!(I2C1->SR1 & I2C_SR1_RXNE));
    
//     /* Read data from Data Register
//      * Reading DR automatically:
//      * 1. Clears RXNE flag
//      * 2. Releases SCL to receive next byte (if ACK was sent)
//      */
//     data = I2C1->DR;
    
//     return data;
// }

/* i2c.c - I2C Driver with Proper Reset and Error Handling */

#include "stm32f411xe.h"
#include "i2c.h"

/* I2C1_Init - Initialize I2C peripheral with full reset */
void I2C1_Init(uint32_t speed)
{
    // Enable clocks
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    
    // CRITICAL: Reset I2C peripheral completely
    // This clears any stuck states from previous attempts
    RCC->APB1RSTR |= RCC_APB1RSTR_I2C1RST;  // Assert reset
    for(volatile uint32_t i = 0; i < 1000; i++);  // Wait
    RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST; // Release reset
    for(volatile uint32_t i = 0; i < 1000; i++);  // Wait for reset to complete
    
    // Configure GPIO pins for I2C
    // PB8 = I2C1_SCL, PB9 = I2C1_SDA
    
    // Set alternate function mode (AF4 for I2C1)
    GPIOB->MODER &= ~((3 << (8*2)) | (3 << (9*2)));
    GPIOB->MODER |= (2 << (8*2)) | (2 << (9*2));
    
    // CRITICAL: Open-drain output type (required for I2C)
    GPIOB->OTYPER |= (1 << 8) | (1 << 9);
    
    // Enable internal pull-ups (in addition to external)
    GPIOB->PUPDR &= ~((3 << (8*2)) | (3 << (9*2)));
    GPIOB->PUPDR |= (1 << (8*2)) | (1 << (9*2));
    
    // High speed
    GPIOB->OSPEEDR |= (3 << (8*2)) | (3 << (9*2));
    
    // Set alternate function to AF4 (I2C1)
    GPIOB->AFR[1] &= ~((0xF << ((8-8)*4)) | (0xF << ((9-8)*4)));
    GPIOB->AFR[1] |= (4 << ((8-8)*4)) | (4 << ((9-8)*4));
    
    // Disable I2C before configuration
    I2C1->CR1 &= ~I2C_CR1_PE;
    
    // Wait for peripheral to be fully disabled
    while(I2C1->CR1 & I2C_CR1_PE);
    
    // Clear all flags by reading SR1 and SR2
    (void)I2C1->SR1;
    (void)I2C1->SR2;
    
    // Configure I2C timing based on speed
    if(speed == I2C_SPEED_STANDARD) {
        // Standard mode: 100 kHz
        // APB1 = 50 MHz, want 100 kHz I2C
        
        // Set APB1 frequency in CR2 (50 MHz)
        I2C1->CR2 = 50;
        
        // Configure CCR for 100 kHz
        // T_high = T_low = CCR * T_PCLK1
        // CCR = F_PCLK1 / (2 * F_I2C)
        // CCR = 50,000,000 / (2 * 100,000) = 250
        I2C1->CCR = 250;
        
        // Configure rise time (TRISE)
        // For standard mode: max rise time = 1000ns
        // TRISE = (1000ns / 20ns) + 1 = 51
        I2C1->TRISE = 51;
        
    } else {
        // Fast mode: 400 kHz
        I2C1->CR2 = 50;
        I2C1->CCR = I2C_CCR_FS | 42;  // Fast mode
        I2C1->TRISE = 16;
    }
    
    // Enable I2C peripheral
    I2C1->CR1 |= I2C_CR1_PE;
    
    // Small delay after enabling
    for(volatile uint32_t i = 0; i < 10000; i++);
}

/* I2C1_Start - Generate START condition */
void I2C1_Start(void)
{
    // Clear any previous ADDR or other flags
    (void)I2C1->SR1;
    (void)I2C1->SR2;
    
    // Generate START condition
    I2C1->CR1 |= I2C_CR1_START;
    
    // Wait for START condition to be generated (SB flag)
    uint32_t timeout = 100000;
    while(!(I2C1->SR1 & I2C_SR1_SB)) {
        if(--timeout == 0) {
            // Timeout - reset and return
            I2C1->CR1 |= I2C_CR1_STOP;
            return;
        }
    }
}

/* I2C1_Stop - Generate STOP condition */
void I2C1_Stop(void)
{
    // Generate STOP condition
    I2C1->CR1 |= I2C_CR1_STOP;
    
    // Small delay for STOP to complete
    for(volatile uint32_t i = 0; i < 1000; i++);
}

/* I2C1_WriteAddress - Send address byte with timeout */
void I2C1_WriteAddress(uint8_t address, uint8_t direction)
{
    // Send address + direction bit
    I2C1->DR = (address << 1) | direction;
    
    // Wait for ADDR flag with timeout
    uint32_t timeout = 100000;
    while(!(I2C1->SR1 & I2C_SR1_ADDR)) {
        if(--timeout == 0) {
            // No ACK received - device not present
            I2C1->CR1 |= I2C_CR1_STOP;
            return;
        }
        
        // Check for acknowledge failure
        if(I2C1->SR1 & I2C_SR1_AF) {
            // Clear AF flag
            I2C1->SR1 &= ~I2C_SR1_AF;
            I2C1->CR1 |= I2C_CR1_STOP;
            return;
        }
    }
    
    // Clear ADDR flag by reading SR1 then SR2
    (void)I2C1->SR1;
    (void)I2C1->SR2;
}

/* I2C1_Write - Write data byte with timeout */
void I2C1_Write(uint8_t data)
{
    // Wait for TXE flag with timeout
    uint32_t timeout = 100000;
    while(!(I2C1->SR1 & I2C_SR1_TXE)) {
        if(--timeout == 0) {
            I2C1->CR1 |= I2C_CR1_STOP;
            return;
        }
    }
    
    // Write data
    I2C1->DR = data;
    
    // Wait for BTF flag with timeout
    timeout = 100000;
    while(!(I2C1->SR1 & I2C_SR1_BTF)) {
        if(--timeout == 0) {
            I2C1->CR1 |= I2C_CR1_STOP;
            return;
        }
    }
}

/* I2C1_Read - Read data byte with ACK/NACK and timeout */
uint8_t I2C1_Read(uint8_t ack)
{
    // Configure ACK/NACK for this byte
    if(ack) {
        I2C1->CR1 |= I2C_CR1_ACK;
    } else {
        I2C1->CR1 &= ~I2C_CR1_ACK;
    }
    
    // Wait for RXNE flag with timeout
    uint32_t timeout = 100000;
    while(!(I2C1->SR1 & I2C_SR1_RXNE)) {
        if(--timeout == 0) {
            I2C1->CR1 |= I2C_CR1_STOP;
            return 0;
        }
    }
    
    // Read and return data
    return I2C1->DR;
}