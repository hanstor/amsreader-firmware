/**
 * @copyright Utilitech AS 2023-2026
 * License: Fair Source
 */

#include <unity.h>

#include "AmsConfiguration.h"

void setUp(void) {
    EEPROM.reset();
}

void tearDown(void) {}

static AmsConfiguration loadConfigurationWith(NetworkConfig& network) {
    uint8_t version = EEPROM_EXPECTED_VERSION;
    EEPROM.put(EEPROM_CONFIG_ADDRESS, version);
    EEPROM.put(CONFIG_NETWORK_START, network);

    AmsConfiguration configuration;
    configuration.load();
    configuration.ackNetworkConfigChange();
    return configuration;
}

static NetworkConfig makeNetworkConfig(bool mdns) {
    NetworkConfig network = {};
    network.mdns = mdns;
    network.mode = 1;
    network.sleep = 1;
    return network;
}

void test_unchanged_network_config_does_not_mark_network_changed(void) {
    NetworkConfig network = makeNetworkConfig(false);
    AmsConfiguration configuration = loadConfigurationWith(network);

    TEST_ASSERT_TRUE(configuration.hasConfig());
    TEST_ASSERT_FALSE(configuration.setNetworkConfig(network));
    TEST_ASSERT_FALSE(configuration.isNetworkConfigChanged());
}

void test_mdns_change_marks_network_changed(void) {
    NetworkConfig network = makeNetworkConfig(false);
    AmsConfiguration configuration = loadConfigurationWith(network);
    network.mdns = true;

    TEST_ASSERT_TRUE(configuration.hasConfig());
    TEST_ASSERT_TRUE(configuration.setNetworkConfig(network));
    TEST_ASSERT_TRUE(configuration.isNetworkConfigChanged());
}

static NetworkConfig makeAccessPointConfig(const char* psk) {
    NetworkConfig network = makeNetworkConfig(false);
    network.mode = 2;
    strcpy(network.ssid, "reader");
    strcpy(network.psk, psk);
    return network;
}

static uint8_t storedNetworkMode(AmsConfiguration& configuration) {
    NetworkConfig stored;
    configuration.getNetworkConfig(stored);
    return stored.mode;
}

void test_access_point_psk_length(void) {
    TEST_ASSERT_FALSE(AmsConfiguration::isValidApPsk(""));
    TEST_ASSERT_FALSE(AmsConfiguration::isValidApPsk("1234567"));
    TEST_ASSERT_TRUE(AmsConfiguration::isValidApPsk("12345678"));
}

void test_access_point_without_psk_is_not_stored(void) {
    NetworkConfig client = makeNetworkConfig(false);
    AmsConfiguration configuration = loadConfigurationWith(client);

    NetworkConfig open = makeAccessPointConfig("");
    TEST_ASSERT_FALSE(configuration.setNetworkConfig(open));
    NetworkConfig tooShort = makeAccessPointConfig("1234567");
    TEST_ASSERT_FALSE(configuration.setNetworkConfig(tooShort));

    TEST_ASSERT_FALSE(configuration.isNetworkConfigChanged());
    TEST_ASSERT_EQUAL_UINT8(1, storedNetworkMode(configuration));
}

void test_access_point_with_psk_is_stored(void) {
    NetworkConfig client = makeNetworkConfig(false);
    AmsConfiguration configuration = loadConfigurationWith(client);

    NetworkConfig ap = makeAccessPointConfig("12345678");
    TEST_ASSERT_TRUE(configuration.setNetworkConfig(ap));
    TEST_ASSERT_EQUAL_UINT8(2, storedNetworkMode(configuration));
}

void test_already_open_access_point_can_still_save_other_fields(void) {
    NetworkConfig open = makeAccessPointConfig("");
    AmsConfiguration configuration = loadConfigurationWith(open);

    strcpy(open.hostname, "renamed");
    TEST_ASSERT_TRUE(configuration.setNetworkConfig(open));

    NetworkConfig stored;
    configuration.getNetworkConfig(stored);
    TEST_ASSERT_EQUAL_STRING("renamed", stored.hostname);
}

static uint16_t readCpuMhz(uint16_t stored) {
    GpioConfig gpio = {};
    gpio.cpuMhz = stored;
    uint8_t version = EEPROM_EXPECTED_VERSION;
    EEPROM.put(EEPROM_CONFIG_ADDRESS, version);
    EEPROM.put(CONFIG_GPIO_START, gpio);
    AmsConfiguration configuration;
    GpioConfig read;
    configuration.getGpioConfig(read);
    return read.cpuMhz;
}

// Bytes left by an older layout must not change the clock of an existing device
void test_cpu_clock_is_high_unless_low_is_stored(void) {
    TEST_ASSERT_EQUAL_UINT16(CPU_MHZ_HIGH, readCpuMhz(0));
    TEST_ASSERT_EQUAL_UINT16(CPU_MHZ_HIGH, readCpuMhz(0xFFFF));
    TEST_ASSERT_EQUAL_UINT16(CPU_MHZ_HIGH, readCpuMhz(240));
    TEST_ASSERT_EQUAL_UINT16(CPU_MHZ_LOW, readCpuMhz(CPU_MHZ_LOW));
    TEST_ASSERT_EQUAL_UINT16(CPU_MHZ_HIGH, readCpuMhz(CPU_MHZ_HIGH));
}

void test_cpu_clock_is_high_by_default(void) {
    AmsConfiguration configuration;
    GpioConfig gpio;
    memset(&gpio, 0xA5, sizeof(gpio));
    configuration.clearGpio(gpio);
    TEST_ASSERT_EQUAL_UINT16(CPU_MHZ_HIGH, gpio.cpuMhz);
}

// setup() clears the pins on every boot for known boards. The chosen clock must survive that
void test_cpu_clock_is_kept_when_only_pins_are_cleared(void) {
    AmsConfiguration configuration;
    GpioConfig gpio = {};
    gpio.cpuMhz = CPU_MHZ_LOW;
    configuration.clearGpio(gpio, false);
    TEST_ASSERT_EQUAL_UINT16(CPU_MHZ_LOW, gpio.cpuMhz);
}

// A GPIO config must not reach into the price config stored after it
void test_gpio_config_fits_its_area(void) {
    TEST_ASSERT_LESS_OR_EQUAL(CONFIG_PRICE_START, CONFIG_GPIO_START + sizeof(GpioConfig));
}

static uint8_t readSsdp(uint8_t stored) {
    NetworkConfig network = makeNetworkConfig(true);
    network.ssdp = stored;
    AmsConfiguration configuration = loadConfigurationWith(network);
    NetworkConfig read;
    configuration.getNetworkConfig(read);
    return read.ssdp;
}

// Bytes left by an older layout must not turn SSDP off
void test_ssdp_is_enabled_for_an_existing_config(void) {
    TEST_ASSERT_EQUAL_UINT8(SSDP_ENABLED, readSsdp(0));
    TEST_ASSERT_EQUAL_UINT8(SSDP_ENABLED, readSsdp(1));
    TEST_ASSERT_EQUAL_UINT8(SSDP_ENABLED, readSsdp(0xFF));
    TEST_ASSERT_EQUAL_UINT8(SSDP_DISABLED, readSsdp(SSDP_DISABLED));
}

void test_ssdp_is_enabled_by_default(void) {
    AmsConfiguration configuration;
    NetworkConfig network;
    memset(&network, 0xA5, sizeof(network));
    configuration.clearNetworkConfig(network);
    TEST_ASSERT_EQUAL_UINT8(SSDP_ENABLED, network.ssdp);
}

void test_ssdp_change_is_stored_and_marks_network_changed(void) {
    NetworkConfig network = makeNetworkConfig(true);
    AmsConfiguration configuration = loadConfigurationWith(network);
    configuration.getNetworkConfig(network);
    TEST_ASSERT_FALSE(configuration.setNetworkConfig(network));
    network.ssdp = SSDP_DISABLED;
    TEST_ASSERT_TRUE(configuration.setNetworkConfig(network));

    NetworkConfig stored;
    configuration.getNetworkConfig(stored);
    TEST_ASSERT_EQUAL_UINT8(SSDP_DISABLED, stored.ssdp);
}

// A network config must not reach into the meter config stored after it
void test_network_config_fits_its_area(void) {
    TEST_ASSERT_LESS_OR_EQUAL(CONFIG_METER_START, CONFIG_NETWORK_START + sizeof(NetworkConfig));
}

static uint8_t readSpotPrice(uint8_t stored) {
    NetworkConfig network = makeNetworkConfig(true);
    UiConfig ui = {};
    ui.showImport = 1;
    ui.showSpotPrice = stored;
    EEPROM.put(CONFIG_UI_START, ui);
    AmsConfiguration configuration = loadConfigurationWith(network);
    UiConfig read;
    configuration.getUiConfig(read);
    return read.showSpotPrice;
}

// Bytes left by an older layout must not turn the spot price on
void test_spot_price_is_hidden_unless_turned_on(void) {
    TEST_ASSERT_EQUAL_UINT8(SPOT_PRICE_HIDDEN, readSpotPrice(0));
    TEST_ASSERT_EQUAL_UINT8(SPOT_PRICE_HIDDEN, readSpotPrice(1));
    TEST_ASSERT_EQUAL_UINT8(SPOT_PRICE_HIDDEN, readSpotPrice(0xFF));
    TEST_ASSERT_EQUAL_UINT8(SPOT_PRICE_HIDDEN, readSpotPrice(0xA4));
    TEST_ASSERT_EQUAL_UINT8(SPOT_PRICE_HIDDEN, readSpotPrice(0xA8));
}

// 0xA5 is what earlier builds stored for both lines, so it must still mean that
void test_spot_price_choice_is_kept(void) {
    TEST_ASSERT_EQUAL_UINT8(0xA5, spotPriceToStored(1));
    for(uint8_t choice = 1; choice <= 3; choice++) {
        TEST_ASSERT_EQUAL_UINT8(choice, spotPriceFromStored(readSpotPrice(spotPriceToStored(choice))));
    }
    TEST_ASSERT_EQUAL_UINT8(SPOT_PRICE_HIDDEN, spotPriceToStored(0));
    TEST_ASSERT_EQUAL_UINT8(SPOT_PRICE_HIDDEN, spotPriceToStored(4));
    TEST_ASSERT_EQUAL_UINT8(0, spotPriceFromStored(SPOT_PRICE_HIDDEN));
}

// A UI config must not reach into the cloud config stored after it
void test_ui_config_fits_its_area(void) {
    TEST_ASSERT_LESS_OR_EQUAL(CONFIG_CLOUD_START, CONFIG_UI_START + sizeof(UiConfig));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_unchanged_network_config_does_not_mark_network_changed);
    RUN_TEST(test_mdns_change_marks_network_changed);
    RUN_TEST(test_access_point_psk_length);
    RUN_TEST(test_access_point_without_psk_is_not_stored);
    RUN_TEST(test_access_point_with_psk_is_stored);
    RUN_TEST(test_already_open_access_point_can_still_save_other_fields);
    RUN_TEST(test_cpu_clock_is_high_unless_low_is_stored);
    RUN_TEST(test_cpu_clock_is_high_by_default);
    RUN_TEST(test_cpu_clock_is_kept_when_only_pins_are_cleared);
    RUN_TEST(test_gpio_config_fits_its_area);
    RUN_TEST(test_ssdp_is_enabled_for_an_existing_config);
    RUN_TEST(test_ssdp_is_enabled_by_default);
    RUN_TEST(test_ssdp_change_is_stored_and_marks_network_changed);
    RUN_TEST(test_network_config_fits_its_area);
    RUN_TEST(test_spot_price_is_hidden_unless_turned_on);
    RUN_TEST(test_spot_price_choice_is_kept);
    RUN_TEST(test_ui_config_fits_its_area);
    return UNITY_END();
}
