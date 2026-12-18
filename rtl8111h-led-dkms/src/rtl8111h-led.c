// SPDX-License-Identifier: GPL-2.0+
/*
 * rtl8111h-led: apply the fixed RJ45 LED mode on the Realtek RTL8111H.
 *
 * Both Seeed reComputer carriers have no LED EEPROM: the LED mode lives in
 * the volatile IO register 0x18 and resets on every power cycle. The
 * in-tree r8168 driver (8.057) has no LED configuration path of its own,
 * so this module re-applies it when the driver binds the device.
 *
 * Fixed mode 0x8222: LED1 (green, netlist U51.26) = link,
 *                    LED2 (yellow, netlist U51.25) = rx activity.
 *
 * Timing: the write is issued on BUS_NOTIFY_BOUND_DRIVER (after the r8168
 * driver has enabled the device and mapped its BARs) and, as a fallback,
 * for every already-bound device found when the module loads. Writing the
 * LED register does not disturb the running driver.
 */
#include <linux/module.h>
#include <linux/pci.h>

#define RTL8111H_VENDOR	0x10ec
#define RTL8111H_DEVICE	0x8168
#define RTL8111H_DRIVER	"r8168"
#define LED_IO_REG	0x18
#define LED_MODE	0x8222	/* LED1 link, LED2 rx, no speed select */

static void rtl8111h_led_apply(struct pci_dev *pdev)
{
	int bar;
	u16 old;

	for (bar = 0; bar < 6; bar++) {
		resource_size_t port = pci_resource_start(pdev, bar);

		if (!port || !(pci_resource_flags(pdev, bar) & IORESOURCE_IO))
			continue;

		old = inw(port + LED_IO_REG);
		if (old != LED_MODE)
			outw(LED_MODE, port + LED_IO_REG);
		dev_info(&pdev->dev, "LED reg 0x%x: 0x%04x -> 0x%04x\n",
			 LED_IO_REG, old, LED_MODE);
		return;
	}
	dev_warn(&pdev->dev, "no IO BAR found for the LED register\n");
}

static bool rtl8111h_match(struct pci_dev *pdev)
{
	return pdev->vendor == RTL8111H_VENDOR &&
	       pdev->device == RTL8111H_DEVICE &&
	       pdev->driver && !strcmp(pdev->driver->name, RTL8111H_DRIVER);
}

static int rtl8111h_led_notifier(struct notifier_block *nb,
				 unsigned long action, void *data)
{
	struct device *dev = data;

	if (action == BUS_NOTIFY_BOUND_DRIVER && dev_is_pci(dev)) {
		struct pci_dev *pdev = to_pci_dev(dev);

		if (rtl8111h_match(pdev))
			rtl8111h_led_apply(pdev);
	}
	return NOTIFY_DONE;
}

static struct notifier_block rtl8111h_led_nb = {
	.notifier_call = rtl8111h_led_notifier,
};

static int __init rtl8111h_led_init(void)
{
	struct pci_dev *pdev = NULL;

	bus_register_notifier(&pci_bus_type, &rtl8111h_led_nb);

	/* cover devices already bound before this module loaded */
	for_each_pci_dev(pdev)
		if (rtl8111h_match(pdev))
			rtl8111h_led_apply(pdev);
	pci_dev_put(pdev);

	return 0;
}

static void __exit rtl8111h_led_exit(void)
{
	bus_unregister_notifier(&pci_bus_type, &rtl8111h_led_nb);
}

module_init(rtl8111h_led_init);
module_exit(rtl8111h_led_exit);

MODULE_AUTHOR("Seeed Studio");
MODULE_DESCRIPTION("Fixed RJ45 LED mode for RTL8111H (IO reg 0x18 = 0x8222)");
MODULE_LICENSE("GPL");
