**Author:** Sandesh Ghimire  
**Email:** sandesh@soccentric.com  
**Website:** https://soccentric.com  
**Copyright:** All rights reserved. Copyright © Sandesh Ghimire and Soccentric  
**License:** MIT License  

# rpi_pwm_generator_using_gpio

## Project Description  

`rpi_pwm_generator_using_gpio` is a comprehensive Linux kernel driver and accompanying userspace test application designed to generate precise Pulse‑Width Modulation (PWM) signals on Raspberry Pi boards using general‑purpose I/O (GPIO) pins. The project demonstrates a full‑stack approach: a kernel module that configures and controls the hardware timer resources, and a lightweight userspace utility that allows developers to experiment with PWM parameters (frequency, duty cycle, polarity) without writing custom C code each time. By leveraging the Linux kernel’s character device interface, the driver exposes a simple API (`/dev/rpi_pwm`) that can be accessed via standard file operations, `ioctl` calls, or sysfs entries, making it easy to integrate into larger projects or scripts.

The driver implements key features such as dynamic allocation of GPIO pins, support for multiple concurrent PWM channels, high‑resolution timing based on the Broadcom BCM2835/2836/2837 SoC timers, and safe cleanup on module unload. The userspace test application provides an intuitive command‑line interface, real‑time monitoring of PWM output via the `gpio` utility, and logging of performance metrics. Additionally, the project includes a comprehensive Makefile, Kconfig integration for kernel builds, and a set of unit tests that validate timing accuracy across a range of frequencies from 1 Hz up to 20 kHz.

By abstracting the complexity of direct hardware manipulation, this project empowers developers, hobbyists, and educators to prototype PWM‑driven devices—such as LED dimmers, motor controllers, and audio signal generators—rapidly and reliably on Raspberry Pi platforms. The modular design encourages extension (e.g., adding DMA‑based waveform generation) while maintaining a clean separation between kernel‑level control and userspace orchestration. This not only accelerates development cycles but also promotes deeper understanding of Linux kernel driver architecture and real‑time GPIO handling.

## Features  

- **Kernel Module**  
  - Registers a character device `/dev/rpi_pwm`.  
  - Supports up to 4 independent PWM channels on any free GPIO pin.  
  - High‑resolution timers for sub‑microsecond accuracy.  
  - Runtime configurable frequency (1 Hz – 20 kHz) and duty cycle (0‑100 %).  
  - Safe concurrency handling and cleanup on module removal.  

- **Userspace Test Application** (`pwm_test`)  
  - Command‑line options: `-p <pin> -f <freq> -d <duty> [-r]` (reverse polarity).  
  - Real‑time status display and optional CSV logging.  
  - Graceful termination with signal handling (SIGINT, SIGTERM).  

- **Development Aids**  
  - Makefile for kernel module compilation (`make`), installation (`make install`), and removal (`make clean`).  
  - Kconfig entry for inclusion in custom kernel builds.  
  - Unit test suite (`tests/`) using `kselftest` framework.  

## Getting Started  

### Prerequisites  

- Raspberry Pi (any model with Linux kernel ≥ 5.4).  
- Kernel headers for the running kernel (`sudo apt-get install raspberrypi-kernel-headers`).  
- Build tools: `gcc`, `make`, `bc`.  

### Build & Install  

```bash
# Clone the repository
git clone https://github.com/soccentric/rpi_pwm_generator_using_gpio.git
cd rpi_pwm_generator_using_gpio

# Build the kernel module
make

# Install the module (requires root)
sudo make install

# Load the module
sudo modprobe rpi_pwm
```

### Running the Test Application  

```bash
# Example: 5 kHz PWM on GPIO18 with 30% duty cycle
sudo ./pwm_test -p 18 -f 5000 -d 30
```

Press **Ctrl‑C** to stop the PWM and unload the driver:

```bash
sudo rmmod rpi_pwm
```

## Contributing  

Contributions are welcome! Please fork the repository, create a feature branch, and submit a pull request. Follow the existing coding style, add relevant unit tests, and update documentation as needed.

## License  

This project is licensed under the **MIT License**. See the `LICENSE` file for full details.