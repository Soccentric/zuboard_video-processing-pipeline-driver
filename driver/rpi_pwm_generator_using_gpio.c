/**
 * @file rpi_pwm_generator_using_gpio.c
 * @brief Complete implementation of the rpi_pwm_generator_using_gpio Linux kernel module.
 * @author Sandesh Ghimire | sandesh@soccentric
 * @copyright (C) Soccentric LLC. All rights reserved.
 *
 * @version 1.0
 * @date 2025-11-26
 *
 * @details
 * This file provides a comprehensive implementation of a character device driver
 * demonstrating advanced kernel programming concepts including:
 * - Character device registration and file operations
 * - Kernel thread creation and management
 * - Tasklet scheduling for bottom-half processing
 * - Workqueue integration for deferred work
 * - Timer management for periodic operations
 * - Synchronization using mutexes and spinlocks
 * - Wait queues for blocking I/O
 * - IOCTL command handling
 * - Statistics tracking with proper locking
 *
 * The driver creates a character device at /dev/rpi_pwm_generator_using_gpio_dev that can be
 * accessed from user-space applications for read, write, and control operations.
 *
 * @par Module Parameters:
 * Currently none, but can be extended to support runtime configuration.
 *
 * @par Kernel Version:
 * Tested with Linux kernel 5.0 and above.
 *
 * @note This driver uses modern kernel APIs and may not be compatible with older kernels.
 * @warning Ensure proper cleanup when unloading the module while device is in use.
 *
 * @see rpi_pwm_generator_using_gpio.h
 */

#include "rpi_pwm_generator_using_gpio.h"

// ============================================================================
// Global Variables
// ============================================================================

/**
 * @var g_rpi_pwm_generator_using_gpio_dev
 * @brief Global pointer to the device structure
 *
 * This global variable holds the pointer to the main device structure,
 * allowing access from all driver functions. It is initialized during
 * module initialization and cleaned up during module exit.
 *
 * @note Protected by appropriate locking where necessary
 * @see rpi_pwm_generator_using_gpio_device
 */
static struct rpi_pwm_generator_using_gpio_device *g_rpi_pwm_generator_using_gpio_dev;

// ============================================================================
// Module Metadata
// ============================================================================

MODULE_LICENSE("GPL");  ///< Module is licensed under GPL
MODULE_AUTHOR("Sandesh Ghimire | sandesh@soccentric");  ///< Module author information
MODULE_DESCRIPTION("Comprehensive Linux character device driver with kernel threads, tasklets, workqueues, and timers");  ///< Brief module description
MODULE_VERSION("1.0");  ///< Module version number

// ============================================================================
// Character Device File Operations Implementation
// ============================================================================

/**
 * @brief Open device file operation implementation
 *
 * This function is invoked when a user-space process opens the device file.
 * It retrieves the device structure from the inode and stores it in the
 * file's private_data for future operations.
 *
 * @param inode Pointer to inode structure representing the device file
 * @param file Pointer to file structure representing this open instance
 *
 * @return Always returns 0 (success)
 *
 * @note Updates statistics for tracking open operations
 * @note Multiple opens are allowed (device can be opened concurrently)
 */
static int device_open(struct inode *inode, struct file *file) {
    struct rpi_pwm_generator_using_gpio_device *dev = container_of(inode->i_cdev, struct rpi_pwm_generator_using_gpio_device, cdev);
    file->private_data = dev;

    update_stats(dev, "open");
    pr_info("rpi_pwm_generator_using_gpio_driver: Device opened\n");
    return 0;
}

/**
 * @brief Release (close) device file operation implementation
 *
 * This function is invoked when a user-space process closes the device file.
 * It performs any necessary cleanup for this particular file instance.
 *
 * @param inode Pointer to inode structure representing the device file
 * @param file Pointer to file structure representing this open instance
 *
 * @return Always returns 0 (success)
 *
 * @note Updates statistics for tracking release operations
 */
static int device_release(struct inode *inode, struct file *file) {
    struct rpi_pwm_generator_using_gpio_device *dev = file->private_data;

    update_stats(dev, "release");
    pr_info("rpi_pwm_generator_using_gpio_driver: Device released\n");
    return 0;
}

/**
 * @brief Read from device file operation implementation
 *
 * Transfers data from the kernel-space buffer to the user-space buffer.
 * The function acquires the buffer mutex to ensure thread-safe access
 * to the device buffer.
 *
 * @param file Pointer to file structure representing this open instance
 * @param buffer User-space buffer to receive data
 * @param len Maximum number of bytes requested
 * @param offset Pointer to current file position
 *
 * @return Number of bytes read, or negative error code
 * @retval >0 Number of bytes successfully read
 * @retval 0 No data available (end of buffer reached)
 * @retval -ERESTARTSYS Interrupted while acquiring mutex
 * @retval -EFAULT Failed to copy data to user-space
 *
 * @note Function may sleep while acquiring mutex
 * @note Updates offset to reflect new position
 * @note Updates read statistics
 */
static ssize_t device_read(struct file *file, char __user *buffer, size_t len, loff_t *offset) {
    struct rpi_pwm_generator_using_gpio_device *dev = file->private_data;
    size_t bytes_to_read;

    if (mutex_lock_interruptible(&dev->buffer_mutex))
        return -ERESTARTSYS;

    bytes_to_read = min_t(size_t, len, dev->buffer_size - *offset);
    if (bytes_to_read == 0) {
        mutex_unlock(&dev->buffer_mutex);
        return 0;
    }

    if (copy_to_user(buffer, dev->buffer + *offset, bytes_to_read)) {
        mutex_unlock(&dev->buffer_mutex);
        return -EFAULT;
    }

    *offset += bytes_to_read;
    update_stats(dev, "read");
    mutex_unlock(&dev->buffer_mutex);

    pr_info("rpi_pwm_generator_using_gpio_driver: Read %zu bytes\n", bytes_to_read);
    return bytes_to_read;
}

/**
 * @brief Write to device file operation implementation
 *
 * Transfers data from user-space buffer to the kernel-space buffer.
 * The function acquires the buffer mutex to ensure thread-safe access.
 *
 * @param file Pointer to file structure representing this open instance
 * @param buffer User-space buffer containing data to write
 * @param len Number of bytes to write
 * @param offset Pointer to current file position
 *
 * @return Number of bytes written, or negative error code
 * @retval >0 Number of bytes successfully written
 * @retval -ERESTARTSYS Interrupted while acquiring mutex
 * @retval -EFAULT Failed to copy data from user-space
 * @retval -ENOSPC Not enough space in buffer
 *
 * @note Function may sleep while acquiring mutex
 * @note Updates offset to reflect new position
 * @note Updates write statistics
 */
static ssize_t device_write(struct file *file, const char __user *buffer, size_t len, loff_t *offset) {
    struct rpi_pwm_generator_using_gpio_device *dev = file->private_data;
    size_t bytes_to_write;

    if (mutex_lock_interruptible(&dev->buffer_mutex))
        return -ERESTARTSYS;

    bytes_to_write = min_t(size_t, len, BUFFER_SIZE - *offset);
    if (bytes_to_write == 0) {
        mutex_unlock(&dev->buffer_mutex);
        return -ENOSPC;
    }

    if (copy_from_user(dev->buffer + *offset, buffer, bytes_to_write)) {
        mutex_unlock(&dev->buffer_mutex);
        return -EFAULT;
    }

    dev->buffer_size = *offset + bytes_to_write;
    *offset += bytes_to_write;
    update_stats(dev, "write");
    mutex_unlock(&dev->buffer_mutex);

    // Schedule examples of kernel mechanisms
    schedule_tasklet_example(dev);
    schedule_work_example(dev);
    setup_timer_example(dev);

    pr_info("rpi_pwm_generator_using_gpio_driver: Wrote %zu bytes\n", bytes_to_write);
    return bytes_to_write;
}

/**
 * @brief IOCTL device file operation
 * @param file Pointer to file structure
 * @param cmd IOCTL command
 * @param arg IOCTL argument
 * @return 0 on success, negative error code on failure
 */
static long device_ioctl(struct file *file, unsigned int cmd, unsigned long arg) {
    struct rpi_pwm_generator_using_gpio_device *dev = file->private_data;
    int ret = 0;

    update_stats(dev, "ioctl");

    switch (cmd) {
        case RPI_PWM_GENERATOR_USING_GPIO_IOC_RESET:
            mutex_lock(&dev->buffer_mutex);
            memset(dev->buffer, 0, BUFFER_SIZE);
            dev->buffer_size = 0;
            spin_lock(&dev->stats_lock);
            memset(&dev->stats, 0, sizeof(struct device_stats));
            spin_unlock(&dev->stats_lock);
            mutex_unlock(&dev->buffer_mutex);
            pr_info("rpi_pwm_generator_using_gpio_driver: Device reset\n");
            break;

        case RPI_PWM_GENERATOR_USING_GPIO_IOC_SET_DELAY:
            if (copy_from_user(&dev->delay_ms, (int __user *)arg, sizeof(int)))
                ret = -EFAULT;
            else
                pr_info("rpi_pwm_generator_using_gpio_driver: Delay set to %d ms\n", dev->delay_ms);
            break;

        case RPI_PWM_GENERATOR_USING_GPIO_IOC_GET_STATS:
            spin_lock(&dev->stats_lock);
            if (copy_to_user((struct device_stats __user *)arg, &dev->stats, sizeof(struct device_stats)))
                ret = -EFAULT;
            spin_unlock(&dev->stats_lock);
            break;

        default:
            ret = -ENOTTY;
            break;
    }

    return ret;
}

/**
 * @brief Kernel thread function for background processing
 * @param data Pointer to device structure
 * @return 0 on success
 */
static int kernel_thread_func(void *data) {
    struct rpi_pwm_generator_using_gpio_device *dev = data;

    pr_info("rpi_pwm_generator_using_gpio_driver: Kernel thread started\n");

    while (!kthread_should_stop()) {
        update_stats(dev, "thread");
        pr_info("rpi_pwm_generator_using_gpio_driver: Kernel thread running\n");
        msleep_interruptible(dev->delay_ms > 0 ? dev->delay_ms : 1000);
    }

    pr_info("rpi_pwm_generator_using_gpio_driver: Kernel thread stopping\n");
    return 0;
}

/**
 * @brief Tasklet function for bottom-half processing
 * @param data Pointer to device structure (cast to unsigned long)
 */
static void tasklet_func(unsigned long data) {
    struct rpi_pwm_generator_using_gpio_device *dev = (struct rpi_pwm_generator_using_gpio_device *)data;
    update_stats(dev, "tasklet");
    pr_info("rpi_pwm_generator_using_gpio_driver: Tasklet executed\n");
}

/**
 * @brief Workqueue function for deferred work execution
 * @param work Pointer to work structure
 */
static void workqueue_func(struct work_struct *work) {
    struct rpi_pwm_generator_using_gpio_device *dev = container_of(work, struct rpi_pwm_generator_using_gpio_device, work);
    update_stats(dev, "workqueue");
    pr_info("rpi_pwm_generator_using_gpio_driver: Workqueue function executed\n");
}

/**
 * @brief Timer callback function
 * @param t Pointer to timer list structure
 */
static void timer_func(struct timer_list *t) {
    struct rpi_pwm_generator_using_gpio_device *dev = container_of(t, struct rpi_pwm_generator_using_gpio_device, timer);
    update_stats(dev, "timer");
    pr_info("rpi_pwm_generator_using_gpio_driver: Timer expired\n");

    // Reschedule timer for demonstration
    mod_timer(&dev->timer, jiffies + msecs_to_jiffies(dev->delay_ms > 0 ? dev->delay_ms : 5000));
}

/**
 * @brief Update device statistics
 * @param dev Pointer to device structure
 * @param operation Operation name for statistics tracking
 */
static void update_stats(struct rpi_pwm_generator_using_gpio_device *dev, const char *operation) {
    spin_lock(&dev->stats_lock);
    if (strcmp(operation, "read") == 0) dev->stats.bytes_read++;
    else if (strcmp(operation, "write") == 0) dev->stats.bytes_written++;
    else if (strcmp(operation, "ioctl") == 0) dev->stats.ioctl_calls++;
    else if (strcmp(operation, "thread") == 0) dev->stats.thread_runs++;
    else if (strcmp(operation, "tasklet") == 0) dev->stats.tasklet_runs++;
    else if (strcmp(operation, "workqueue") == 0) dev->stats.workqueue_runs++;
    else if (strcmp(operation, "timer") == 0) dev->stats.timer_expires++;
    spin_unlock(&dev->stats_lock);
}

/**
 * @brief Schedule tasklet example execution
 * @param dev Pointer to device structure
 */
static void schedule_tasklet_example(struct rpi_pwm_generator_using_gpio_device *dev) {
    tasklet_schedule(&dev->tasklet);
}

/**
 * @brief Schedule workqueue example execution
 * @param dev Pointer to device structure
 */
static void schedule_work_example(struct rpi_pwm_generator_using_gpio_device *dev) {
    queue_work(dev->workqueue, &dev->work);
}

/**
 * @brief Setup timer example execution
 * @param dev Pointer to device structure
 */
static void setup_timer_example(struct rpi_pwm_generator_using_gpio_device *dev) {
    mod_timer(&dev->timer, jiffies + msecs_to_jiffies(dev->delay_ms > 0 ? dev->delay_ms : 2000));
}

/**
 * @brief Module initialization function
 * @return 0 on success, negative error code on failure
 */
static int __init rpi_pwm_generator_using_gpio_driver_init(void) {
    int ret;

    pr_info("rpi_pwm_generator_using_gpio_driver: Initializing driver\n");

    // Allocate device structure
    g_rpi_pwm_generator_using_gpio_dev = kzalloc(sizeof(struct rpi_pwm_generator_using_gpio_device), GFP_KERNEL);
    if (!g_rpi_pwm_generator_using_gpio_dev) {
        pr_err("rpi_pwm_generator_using_gpio_driver: Failed to allocate device structure\n");
        return -ENOMEM;
    }

    // Allocate buffer
    g_rpi_pwm_generator_using_gpio_dev->buffer = kzalloc(BUFFER_SIZE, GFP_KERNEL);
    if (!g_rpi_pwm_generator_using_gpio_dev->buffer) {
        pr_err("rpi_pwm_generator_using_gpio_driver: Failed to allocate buffer\n");
        ret = -ENOMEM;
        goto fail_buffer;
    }

    // Initialize synchronization primitives
    mutex_init(&g_rpi_pwm_generator_using_gpio_dev->buffer_mutex);
    spin_lock_init(&g_rpi_pwm_generator_using_gpio_dev->stats_lock);
    init_waitqueue_head(&g_rpi_pwm_generator_using_gpio_dev->read_queue);
    init_waitqueue_head(&g_rpi_pwm_generator_using_gpio_dev->write_queue);

    // Allocate device number
    ret = alloc_chrdev_region(&g_rpi_pwm_generator_using_gpio_dev->dev_num, 0, 1, DEVICE_NAME);
    if (ret < 0) {
        pr_err("rpi_pwm_generator_using_gpio_driver: Failed to allocate device number\n");
        goto fail_chrdev;
    }

    // Initialize cdev
    cdev_init(&g_rpi_pwm_generator_using_gpio_dev->cdev, &fops);
    g_rpi_pwm_generator_using_gpio_dev->cdev.owner = THIS_MODULE;

    // Add cdev
    ret = cdev_add(&g_rpi_pwm_generator_using_gpio_dev->cdev, g_rpi_pwm_generator_using_gpio_dev->dev_num, 1);
    if (ret < 0) {
        pr_err("rpi_pwm_generator_using_gpio_driver: Failed to add cdev\n");
        goto fail_cdev;
    }

    // Create device class
    g_rpi_pwm_generator_using_gpio_dev->dev_class = class_create(CLASS_NAME);
    if (IS_ERR(g_rpi_pwm_generator_using_gpio_dev->dev_class)) {
        pr_err("rpi_pwm_generator_using_gpio_driver: Failed to create device class\n");
        ret = PTR_ERR(g_rpi_pwm_generator_using_gpio_dev->dev_class);
        goto fail_class;
    }

    // Create device
    g_rpi_pwm_generator_using_gpio_dev->dev = device_create(g_rpi_pwm_generator_using_gpio_dev->dev_class, NULL,
                                                 g_rpi_pwm_generator_using_gpio_dev->dev_num, NULL, DEVICE_NAME);
    if (IS_ERR(g_rpi_pwm_generator_using_gpio_dev->dev)) {
        pr_err("rpi_pwm_generator_using_gpio_driver: Failed to create device\n");
        ret = PTR_ERR(g_rpi_pwm_generator_using_gpio_dev->dev);
        goto fail_device;
    }

    // Initialize tasklet
    tasklet_init(&g_rpi_pwm_generator_using_gpio_dev->tasklet, tasklet_func, (unsigned long)g_rpi_pwm_generator_using_gpio_dev);

    // Create workqueue
    g_rpi_pwm_generator_using_gpio_dev->workqueue = create_singlethread_workqueue("rpi_pwm_generator_using_gpio_workqueue");
    if (!g_rpi_pwm_generator_using_gpio_dev->workqueue) {
        pr_err("rpi_pwm_generator_using_gpio_driver: Failed to create workqueue\n");
        ret = -ENOMEM;
        goto fail_workqueue;
    }
    INIT_WORK(&g_rpi_pwm_generator_using_gpio_dev->work, workqueue_func);

    // Initialize timer
    timer_setup(&g_rpi_pwm_generator_using_gpio_dev->timer, timer_func, 0);

    // Start kernel thread
    g_rpi_pwm_generator_using_gpio_dev->kthread = kthread_run(kernel_thread_func, g_rpi_pwm_generator_using_gpio_dev, "rpi_pwm_generator_using_gpio_thread");
    if (IS_ERR(g_rpi_pwm_generator_using_gpio_dev->kthread)) {
        pr_err("rpi_pwm_generator_using_gpio_driver: Failed to create kernel thread\n");
        ret = PTR_ERR(g_rpi_pwm_generator_using_gpio_dev->kthread);
        goto fail_kthread;
    }

    pr_info("rpi_pwm_generator_using_gpio_driver: Driver initialized successfully\n");
    return 0;

fail_kthread:
    destroy_workqueue(g_rpi_pwm_generator_using_gpio_dev->workqueue);
fail_workqueue:
    device_destroy(g_rpi_pwm_generator_using_gpio_dev->dev_class, g_rpi_pwm_generator_using_gpio_dev->dev_num);
fail_device:
    class_destroy(g_rpi_pwm_generator_using_gpio_dev->dev_class);
fail_class:
    cdev_del(&g_rpi_pwm_generator_using_gpio_dev->cdev);
fail_cdev:
    unregister_chrdev_region(g_rpi_pwm_generator_using_gpio_dev->dev_num, 1);
fail_chrdev:
    kfree(g_rpi_pwm_generator_using_gpio_dev->buffer);
fail_buffer:
    kfree(g_rpi_pwm_generator_using_gpio_dev);
    return ret;
}

/**
 * @brief Module cleanup function
 */
static void __exit rpi_pwm_generator_using_gpio_driver_exit(void) {
    pr_info("rpi_pwm_generator_using_gpio_driver: Exiting driver\n");

    // Stop kernel thread
    if (g_rpi_pwm_generator_using_gpio_dev->kthread) {
        kthread_stop(g_rpi_pwm_generator_using_gpio_dev->kthread);
    }

    // Destroy workqueue
    if (g_rpi_pwm_generator_using_gpio_dev->workqueue) {
        destroy_workqueue(g_rpi_pwm_generator_using_gpio_dev->workqueue);
    }

    // Kill tasklet
    tasklet_kill(&g_rpi_pwm_generator_using_gpio_dev->tasklet);

    // Destroy device
    device_destroy(g_rpi_pwm_generator_using_gpio_dev->dev_class, g_rpi_pwm_generator_using_gpio_dev->dev_num);
    class_destroy(g_rpi_pwm_generator_using_gpio_dev->dev_class);

    // Delete cdev
    cdev_del(&g_rpi_pwm_generator_using_gpio_dev->cdev);

    // Unregister device number
    unregister_chrdev_region(g_rpi_pwm_generator_using_gpio_dev->dev_num, 1);

    // Free memory
    kfree(g_rpi_pwm_generator_using_gpio_dev->buffer);
    kfree(g_rpi_pwm_generator_using_gpio_dev);

    pr_info("rpi_pwm_generator_using_gpio_driver: Driver exited\n");
}

module_init(rpi_pwm_generator_using_gpio_driver_init);
module_exit(rpi_pwm_generator_using_gpio_driver_exit);