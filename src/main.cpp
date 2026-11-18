#include <Arduino.h>

#include "pinout.h"

#define ENCODER_PPR 50 // Pulses per revolution for the encoder
#define SUPPLY_VOLTAGE 50.0 // Supply voltage for the motor

volatile unsigned int encoder_count = 0;
unsigned long last_encoder_time = 0;
float rpm = 0.0;
int motor_pwm_value = 0;

void encoder_isr() {
  // Handle encoder interrupt
  encoder_count++;
}

float analog_to_voltage(int analog_value) {
  // Convert analog reading (0-1023) to voltage (0-5V)
  return (analog_value / 1023.0) * 5.0;
}

float voltage_to_temperature(float voltage) {
  // Convert thermistor voltage to temperature (Celsius)
  float resistance = (voltage / 12.0 * 10.0) / (1 - (voltage / 12.0));
  return (3.3063 - resistance) / 0.04792; 
}

float maf_to_windspeed(float voltage, float temperature) {
  // Convert MAF reading to wind speed (m/s)
  return pow((voltage - 0.7325 + 0.00134 * temperature) / 0.4439, 2.0);
}

float encoder_to_rpm(unsigned int count, unsigned long time_interval) {
  // Convert encoder count to RPM
  float rpm = ((static_cast<float>(count) / time_interval) * 60.0 * 1000.0 / ENCODER_PPR);
  // Reset encoder count
  encoder_count = 0;
  last_encoder_time = millis();
  return rpm; // time_interval in milliseconds
}

float pwm_to_voltage(int pwm_value) {
  // Convert PWM value (0-255) to voltage (0-5V)
  return SUPPLY_VOLTAGE * (static_cast<float>(pwm_value) / 255.0);
}

void setup() {
  pinMode(MOTOR_PWM_PIN, OUTPUT);
  pinMode(ENCONDER_PIN, INPUT);
  pinMode(WIND_SPEED_PIN, INPUT);
  pinMode(THERMISTOR_PIN, INPUT);

  attachInterrupt(digitalPinToInterrupt(ENCONDER_PIN), encoder_isr, RISING);

  Serial.begin(9600);
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    bool valid_input = input.length() > 0;
    for (unsigned int i = 0; valid_input && i < input.length(); i++) {
      valid_input = isDigit(input[i]);
    }

    int requested_pwm = input.toInt();
    if (valid_input && requested_pwm >= 0 && requested_pwm <= 255) {
      motor_pwm_value = requested_pwm;
    } else if (input.length() > 0) {
      Serial.println("Enter a PWM value from 0 to 255.");
    }
  }

  // Read sensor values
  int wind_speed_analog = analogRead(WIND_SPEED_PIN);
  int thermistor_analog = analogRead(THERMISTOR_PIN);
  float wind_speed_voltage = analog_to_voltage(wind_speed_analog);
  float thermistor_voltage = analog_to_voltage(thermistor_analog);
  float temperature = voltage_to_temperature(thermistor_voltage);
  float wind_speed = maf_to_windspeed(wind_speed_voltage, temperature);

  if( millis() - last_encoder_time >= 1000) { // Update RPM every second
    rpm = encoder_to_rpm(encoder_count, millis() - last_encoder_time);
  }
  

  // Print values to serial monitor
  Serial.print("Wind Speed: ");
  Serial.print(wind_speed);
  Serial.print(" m/s, Temperature: ");
  Serial.print(temperature);
  Serial.print(" C, RPM: ");
  Serial.print(rpm);
  Serial.print(", Motor PWM: ");
  Serial.print(motor_pwm_value);
  Serial.print(", Vavg: ");
  Serial.println(pwm_to_voltage(motor_pwm_value));

  analogWrite(MOTOR_PWM_PIN, motor_pwm_value); // Set motor speed (0-255)
}
