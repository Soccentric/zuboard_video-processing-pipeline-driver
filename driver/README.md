**Author:** Sandesh Ghimire  
**Email:** sandesh@soccentric.com  
**Website:** https://soccentric.com  
**Copyright:** All rights reserved. Copyright © Sandesh Ghimire and Soccentric  
**License:** MIT License  

# rpi_pwm_generator_using_gpio

## Project Description  

The **rpi_pwm_generator_using_gpio** project delivers a fully‑featured Linux kernel driver that turns any general‑purpose I/O (GPIO) pin on a Raspberry Pi into a hardware‑timed Pulse‑Width Modulation (PWM) source. By leveraging the high‑resolution timers and the kernel's GPIO subsystem, the driver provides deterministic PWM signals without requiring the built‑in hardware PWM peripherals, which are limited in number and often already occupied by other functions (audio, camera, etc.). A lightweight userspace utility accompanies the driver, allowing developers and hobbyists to configure frequency, duty cycle, and polarity on‑the‑fly via simple command‑line arguments or via a sysfs interface.

### Purpose  

Modern Raspberry Pi deployments frequently need more PWM channels than the SoC natively offers, especially in robotics, LED dimming, motor control, and custom communication protocols. This driver fills that gap by abstracting GPIO pins into PWM endpoints, giving the kernel scheduler control over timing while preserving low CPU overhead. The implementation follows the Linux Device Model, supports dynamic device tree overlay, and integrates cleanly with the existing PWM framework, making it compatible with standard PWM‑aware applications (e.g., `pwm-fan`, `pwm-ctrl`, and user‑space libraries).

### Features  

- **Multi‑channel support:** instantiate up to 32 independent PWM streams on any free GPIO pin.  
- **High‑resolution timing:** configurable frequencies from 1 Hz up to 20 kHz with sub‑microsecond duty‑cycle granularity.  
- **Dynamic configuration:** adjust frequency, duty cycle, and polarity at runtime via sysfs (`/sys/class/pwm/...`) or the bundled CLI tool.  
- **Power‑efficient operation:** leverages kernel hrtimers and avoids busy‑waiting loops, minimizing wake‑ups and CPU load.  
- **Device‑tree friendly:** simple overlay syntax to declare PWM‑GPIO bindings, enabling automated provisioning on boot.  
- **Robust error handling:** validates pin availability, prevents resource conflicts, and provides clear diagnostic messages via `dmesg`.  

### Benefits  

By abstracting PWM generation to GPIO, developers gain unprecedented flexibility when designing multi‑motor platforms, LED matrices, or custom communication buses where each channel demands an independent PWM waveform. The driver’s integration with the standard PWM subsystem means existing tools and libraries can be reused without code changes, accelerating development cycles. Moreover, the userspace application offers an intuitive interface for rapid prototyping, while the kernel module ensures production‑grade stability and real‑time performance. The MIT‑licensed codebase encourages community contributions, fostering a collaborative ecosystem around Raspberry Pi hardware control.

---  

**Getting Started**  

```bash
# Clone the repository
git clone https://github.com/soccentric/rpi_pwm_generator_using_gpio.git
cd rpi_pwm_generator_using_gpio

# Build the kernel module
make

# Load the module (replace <gpio> with the desired pin number)
sudo insmod rpi_pwm_generator_using_gpio.ko gpio=<gpio>

# Verify via sysfs
cat /sys/class/pwm/pwmchip0/pwm0/period
cat /sys/class/pwm/pwmchip0/pwm0/duty_cycle
```

For detailed usage instructions, see the `docs/` folder and the `README_USER.md` shipped with the project.  

---  

**Contributing**  

Contributions are welcome! Please fork the repository, create a feature branch, and submit a pull request. Follow the coding style guidelines outlined in `CONTRIBUTING.md`.  

---  

**Support**  

For bugs, feature requests, or general inquiries, open an issue on GitHub or contact the author at **sandesh@soccentric.com**.  

---  

*Happy hacking!*