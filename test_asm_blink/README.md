Required gcc-arm-none-eabi

To compile :
```
arm-none-eabi-as -mcpu=cortex-m4 -mthumb -mthumb-interwork -mfpu=fpv4-sp-d16 -mfloat-abi=softfp  blink_leds.S -o blink_leds && arm-none-eabi-objcopy -O binary --only-section=.text blink_leds blink_leds 
```

To disasm:

```
arm-none-eabi-objdump -D -s -b binary -m armv7e-m -Mforce-thumb blink_leds 

```

View hex with `xxd -c 4 blink_leds`


