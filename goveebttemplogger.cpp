/////////////////////////////////////////////////////////////////////////////
// Copyright (C) 2024 William C Bonner
//
//	MIT License
//
//	Permission is hereby granted, free of charge, to any person obtaining a copy
//	of this software and associated documentation files(the "Software"), to deal
//	in the Software without restriction, including without limitation the rights
//	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
//	copies of the Software, and to permit persons to whom the Software is
//	furnished to do so, subject to the following conditions :
//
//	The above copyright notice and this permission notice shall be included in all
//	copies or substantial portions of the Software.
//
//	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.IN NO EVENT SHALL THE
//	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
//	SOFTWARE.
//
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// GoveeBTTempLogger is designed as a project to run on a Raspberry Pi with
// Bluetooth Low Energy support. It listens for advertisments from Govee
// https://www.govee.com/product/thermometers-hygrometers/indoor-thermometers-hygrometers
// Currently the H5074, GVH5075, and GVH5177 are decoded and logged.
// Each unit has its data logged to it's own file, with a new file created daily.
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
//
// Links I've found useful in learning about Bluetooth Low Energy (BLE) or Govee
// https://github.com/Thrilleratplay/GoveeWatcher
// https://github.com/neilsheps/GoveeTemperatureAndHumidity
// https://github.com/carsonmcdonald/bluez-experiments/blob/master/experiments/scantest.c
// https://people.csail.mit.edu/albert/bluez-intro/index.html
// https://reelyactive.github.io/ble-identifier-reference.html
// https://ukbaz.github.io/howto/beacon_scan_cmd_line.html
// https://github.com/ukBaz/ukBaz.github.io/blob/master/howto/beacon_scan_cmd_line.html
// http://kktechkaizen.blogspot.com/2014/10/bluetooth-technology-overview.html
// https://github.com/microsoftarchive/msdn-code-gallery-microsoft/tree/master/Official%20Windows%20Platform%20Sample/Bluetooth%20LE%20Explorer%20sample
// https://docs.microsoft.com/en-us/windows/win32/bluetooth/bluetooth-programming-with-windows-sockets
// https://www.reddit.com/r/Govee/comments/f1dfcd/home_assistant_component_for_h5074_and_h5075/fi7hnic/
// https://unix.stackexchange.com/questions/96106/bluetooth-le-scan-as-non-root
// https://docs.microsoft.com/en-us/cpp/linux/configure-a-linux-project?view=vs-2017
// https://reelyactive.github.io/diy/best-practices-ble-identifiers/
// https://github.com/pauloborges/bluez/blob/master/doc/mgmt-api.txt
// https://gist.github.com/mironovdm/cb7f47e8d898e9a3977fc888d990e8a9
// https://www.argenox.com/library/bluetooth-low-energy/using-raspberry-pi-ble/
//

#include <algorithm>
#include <array>
#include <cerrno>       // errno
#include <cassert>
#include <cfloat>
#include <climits>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dbus/dbus.h> //  sudo apt install libdbus-1-dev
#include <fcntl.h>      // open, O_NONBLOCK
#include <filesystem>
#include <fstream>
#include <getopt.h>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <linux/rfkill.h>
#include <locale>
#include <map>
#include <openssl/evp.h> // sudo apt install libssl-dev
#include <openssl/provider.h>
#include <netdb.h>
#include <queue>
#include <random>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h> // For close()
#include <utime.h>
#include <vector>
#ifdef _BLUEZ_HCI_
#include <arpa/inet.h>
#include <bluetooth/bluetooth.h> // apt install libbluetooth-dev
#include <bluetooth/hci.h>
#include <bluetooth/hci_lib.h>
#include <bluetooth/l2cap.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include "att-types.h"
#include "uuid.h"
#endif // _BLUEZ_HCI_
#ifndef __BLUETOOTH_H
/* BD Address */
typedef struct {
	uint8_t b[6];
} __attribute__((packed)) bdaddr_t;
#endif // !bdaddr_t
#include "wimiso8601.h"
#if !defined(__GLIBC__)
    #define stat64 stat
#endif
/////////////////////////////////////////////////////////////////////////////
#if __has_include("goveebttemplogger-version.h")
#include "goveebttemplogger-version.h"
#endif
#ifndef GoveeBTTempLogger_VERSION
#define GoveeBTTempLogger_VERSION "(non-CMake)"
#endif // !GoveeBTTempLogger_VERSION
/////////////////////////////////////////////////////////////////////////////
static const std::string ProgramVersionString("GoveeBTTempLogger Version " GoveeBTTempLogger_VERSION " Built on: " __DATE__ " at " __TIME__);
/////////////////////////////////////////////////////////////////////////////
#ifdef _BLUEZ_HCI_
#ifndef BT_HCI_CMD_LE_SET_EXT_SCAN_PARAMS
#define BT_HCI_CMD_LE_SET_EXT_SCAN_PARAMS		0x2041
int hci_le_set_ext_scan_parameters(int dd, uint8_t type, uint16_t interval, uint16_t window, uint8_t own_type, uint8_t filter, int to)
{
	struct bt_hci_cmd_le_set_ext_scan_params {
		uint8_t  own_addr_type;
		uint8_t  filter_policy;
		uint8_t  num_phys;
		uint8_t  type;
		uint16_t interval;
		uint16_t window;
	} __attribute__((packed)) param_cp;
	memset(&param_cp, 0, sizeof(param_cp));
	param_cp.type = type;
	param_cp.interval = interval;
	param_cp.window = window;
	param_cp.own_addr_type = own_type;
	param_cp.filter_policy = filter;
	param_cp.num_phys = 1;
	uint8_t status = 0;
	struct hci_request rq;
	memset(&rq, 0, sizeof(rq));
	rq.ogf = OGF_LE_CTL;
	rq.ocf = BT_HCI_CMD_LE_SET_EXT_SCAN_PARAMS;
	rq.cparam = &param_cp;
	rq.clen = sizeof(bt_hci_cmd_le_set_ext_scan_params);
	rq.rparam = &status;
	rq.rlen = 1;
	if (hci_send_req(dd, &rq, to) < 0)
		return -1;
	if (status) {
		errno = EIO;
		return -1;
	}
	return 0;
}
#endif // !BT_HCI_CMD_LE_SET_EXT_SCAN_PARAMS
#ifndef BT_HCI_CMD_LE_SET_EXT_SCAN_ENABLE
#define BT_HCI_CMD_LE_SET_EXT_SCAN_ENABLE		0x2042
int hci_le_set_ext_scan_enable(int dd, uint8_t enable, uint8_t filter_dup, int to)
{
	struct bt_hci_cmd_le_set_ext_scan_enable {
		uint8_t  enable;
		uint8_t  filter_dup;
		uint16_t duration;
		uint16_t period;
	} __attribute__((packed)) scan_cp;
	memset(&scan_cp, 0, sizeof(scan_cp));
	scan_cp.enable = enable;
	scan_cp.filter_dup = filter_dup;
	uint8_t status = 0;
	struct hci_request rq;
	memset(&rq, 0, sizeof(rq));
	rq.ogf = OGF_LE_CTL;
	rq.ocf = BT_HCI_CMD_LE_SET_EXT_SCAN_ENABLE;
	rq.cparam = &scan_cp;
	rq.clen = sizeof(scan_cp);
	rq.rparam = &status;
	rq.rlen = 1;
	if (hci_send_req(dd, &rq, to) < 0)
		return -1;
	if (status) {
		errno = EIO;
		return -1;
	}
	return 0;
}
#endif // !BT_HCI_CMD_LE_SET_EXT_SCAN_ENABLE
#ifndef BT_HCI_CMD_LE_SET_RANDOM_ADDRESS
// 2023-11-29 Added this function to fix problem with Raspberry Pi Zero 2 W Issue https://github.com/wcbonner/GoveeBTTempLogger/issues/50
int hci_le_set_random_address(int dd, int to)
{
	le_set_random_address_cp scan_cp{ 0 };
	std::default_random_engine generator(std::chrono::system_clock::now().time_since_epoch().count());	// 2023-12-01 switch to c++ std library <random>
	for (auto& b : scan_cp.bdaddr.b)
		b = generator() % 256;
	uint8_t status = 0;
	struct hci_request rq;
	memset(&rq, 0, sizeof(rq));
	rq.ogf = OGF_LE_CTL;
	rq.ocf = OCF_LE_SET_RANDOM_ADDRESS;
	rq.cparam = &scan_cp;
	rq.clen = sizeof(scan_cp);
	rq.rparam = &status;
	rq.rlen = 1;
	if (hci_send_req(dd, &rq, to) < 0)
		return -1;
	if (status) {
		errno = EIO;
		return -1;
	}
	return 0;
}
#endif // BT_HCI_CMD_LE_SET_RANDOM_ADDRESS
int hci_le_create_conn_cancel(int dd, const bdaddr_t* bdaddr, int to)
{
	//struct bt_hci_cp_le_create_conn_cancel {
	//	bdaddr_t bdaddr;
	//} __attribute__((packed)) cp;
	//memset(&cp, 0, sizeof(cp));
	//bacpy(&cp.bdaddr, bdaddr);
	//uint8_t status = 0;
	//struct hci_request rq;
	//memset(&rq, 0, sizeof(rq));
	//rq.ogf = OGF_LE_CTL;
	//rq.ocf = OCF_LE_CREATE_CONN_CANCEL;
	//rq.cparam = &cp;
	//rq.clen = sizeof(cp);
	//rq.rparam = &status;
	//rq.rlen = 1;
	//if (hci_send_req(dd, &rq, to) < 0)
	//	return -1;
	//if (status) {
	//	errno = EIO;
	//	return -1;
	//}

	//uint16_t HCI_OCF_LE_CREATE_CONN_CANCEL = 0x3D; // HCI_LE_Create_Connection_Cancel OCF
	//uint16_t HCI_OGF_LE = 0x08; // Opcode Group Field for LE commands
	return hci_send_cmd(dd, OGF_LE_CTL, OCF_LE_CREATE_CONN_CANCEL, 0, NULL);;
}
#endif // _BLUEZ_HCI_
/////////////////////////////////////////////////////////////////////////////
int ConsoleVerbosity(1);
std::string ConsoleRed; // Global variables for console colors. These are set to ANSI escape sequences if the console supports it, otherwise they are empty strings.
std::string ConsoleGreen;
std::string ConsoleYellow;
std::string ConsoleBlue;
std::string ConsoleMagenta;
std::string ConsoleCyan;
std::string ConsoleWhite;
std::string ConsoleReset;
bool UseBluetooth(true);
std::filesystem::path LogDirectory;	// If this remains empty, log Files are not created.
std::filesystem::path CacheDirectory;	// If this remains empty, cache Files are not used. Cache Files should greatly speed up startup of the program if logged data runs multiple years over many devices.
std::filesystem::path SVGDirectory;	// If this remains empty, SVG Files are not created. If it's specified, _day, _week, _month, and _year.svg files are created for each bluetooth address seen.
int SVGBattery(0); // 0x01 = Draw Battery line on daily, 0x02 = Draw Battery line on weekly, 0x04 = Draw Battery line on monthly, 0x08 = Draw Battery line on yearly
int SVGMinMax(0); // 0x01 = Draw Temperature and Humiditiy Minimum and Maximum line on daily, 0x02 = on weekly, 0x04 = on monthly, 0x08 = on yearly
bool SVGFahrenheit(true);
std::filesystem::path SVGTitleMapFilename;
std::filesystem::path SVGIndexFilename;
int LogFileTime(60);
int MinutesAverage(5);
int DaysBetweenDataDownload(0);
int MaxMinutesBetweenBluetoothAdvertisments(0);
// The following details were taken from https://github.com/oetiker/mrtg
const size_t DAY_COUNT(600);			/* 400 samples is 33.33 hours */
const size_t WEEK_COUNT(600);			/* 400 samples is 8.33 days */
const size_t MONTH_COUNT(600);			/* 400 samples is 33.33 days */
const size_t YEAR_COUNT(2 * 366);		/* 1 sample / day, 366 days, 2 years */
const size_t DAY_SAMPLE(5 * 60);		/* Sample every 5 minutes */
const size_t WEEK_SAMPLE(30 * 60);		/* Sample every 30 minutes */
const size_t MONTH_SAMPLE(2 * 60 * 60);	/* Sample every 2 hours */
const size_t YEAR_SAMPLE(24 * 60 * 60);	/* Sample every 24 hours */
/////////////////////////////////////////////////////////////////////////////
// Class I'm using for storing raw data from the Govee thermometers
enum class ThermometerType
{
	Unknown = 0,
	H5072 = 5072,
	H5074 = 5074,
	H5075 = 5075,
	H5100 = 5100,
	H5101 = 5101,
	H5104 = 5104,
	H5105 = 5105,
	H5110 = 5110,
	H5111 = 5111,
	H5174 = 5174,
	H5177 = 5177,
	H5179 = 5179,
	H5181 = 5181,
	H5182 = 5182,
	H5183 = 5183,
	H5184 = 5184,
	H5055 = 5055,
	RUUVI = 5,
}; 
std::string ThermometerType2String(const ThermometerType GoveeModel)
{
	switch (GoveeModel)
	{
	case ThermometerType::Unknown:
		return(std::string("(Unknown)"));
	case ThermometerType::H5072:
		return(std::string("(GVH5072)"));
	case ThermometerType::H5074:
		return(std::string("(GVH5074)"));
	case ThermometerType::H5075:
		return(std::string("(GVH5075)"));
	case ThermometerType::H5100:
		return(std::string("(GVH5100)"));
	case ThermometerType::H5101:
		return(std::string("(GVH5101)"));
	case ThermometerType::H5104:
		return(std::string("(GVH5104)"));
	case ThermometerType::H5105:
		return(std::string("(GVH5105)"));
	case ThermometerType::H5110:
		return(std::string("(GVH5110)"));
	case ThermometerType::H5111:
		return(std::string("(GVH5111)"));
	case ThermometerType::H5174:
		return(std::string("(GVH5174)"));
	case ThermometerType::H5177:
		return(std::string("(GVH5177)"));
	case ThermometerType::H5179:
		return(std::string("(GVH5179)"));
	case ThermometerType::H5181:
		return(std::string("(GVH5181)"));
	case ThermometerType::H5182:
		return(std::string("(GVH5182)"));
	case ThermometerType::H5183:
		return(std::string("(GVH5183)"));
	case ThermometerType::H5184:
		return(std::string("(GVH5184)"));
	case ThermometerType::H5055:
		return(std::string("(GVH5055)"));
	case ThermometerType::RUUVI:
		return(std::string("(Ruuvi)"));
	}
	return(std::string("(ThermometerType::Unknown)"));
}
ThermometerType String2ThermometerType(const std::string Text)
{
	ThermometerType rval = ThermometerType::Unknown;
	// https://regex101.com/ and https://en.cppreference.com/w/cpp/regex/regex_search
	if (std::regex_search(Text, std::regex("GVH5100")))
		rval = ThermometerType::H5100;
	else if (std::regex_search(Text, std::regex("GVH5101")))
		rval = ThermometerType::H5101;
	else if (std::regex_search(Text, std::regex("GVH5104")))
		rval = ThermometerType::H5104;
	else if (std::regex_search(Text, std::regex("GVH5105")))
		rval = ThermometerType::H5105;
	else if (std::regex_search(Text, std::regex("GVH5110")))
		rval = ThermometerType::H5110;
	else if (std::regex_search(Text, std::regex("GVH5111|GV5111")))
		rval = ThermometerType::H5111;
	else if (std::regex_search(Text, std::regex("GVH5174")))
		rval = ThermometerType::H5174;
	else if (std::regex_search(Text, std::regex("GVH5177")))
		rval = ThermometerType::H5177;
	else if (std::regex_search(Text, std::regex("GVH5072")))
		rval = ThermometerType::H5072;
	else if (std::regex_search(Text, std::regex("GVH5075")))
		rval = ThermometerType::H5075;
	else if (std::regex_search(Text, std::regex("Govee_H5074|GVH5074")))
		rval = ThermometerType::H5074;
	else if (std::regex_search(Text, std::regex("Govee_H5179|GV5179|GVH5179")))
		rval = ThermometerType::H5179;
	//The Bluetooth SIG maintains a list of "Assigned Numbers" that includes those UUIDs found in the sample app: https://www.bluetooth.com/specifications/assigned-numbers/
	//Although UUIDs are 128 bits in length, the assigned numbers for Bluetooth LE are listed as 16 bit hex values because the lower 96 bits are consistent across a class of attributes.
	//For example, all BLE characteristic UUIDs are of the form:
	//0000XXXX-0000-1000-8000-00805f9b34fb
	else if (std::regex_search(Text, std::regex("GVH5181|00008151-0000-1000-8000-00805f9b34fb")))
		rval = ThermometerType::H5181;
	else if (std::regex_search(Text, std::regex("GVH5182|00008251-0000-1000-8000-00805f9b34fb")))
		rval = ThermometerType::H5182;
	//[2024-08-15T16:07:11] [C3:31:30:30:13:27] UUIDs: 00008251-0000-1000-8000-00805f9b34fb
	//[2024-08-15T16:07:11] [C3:31:30:30:13:27] ManufacturerData: *** Meat Thermometer ***  1330:2701000101e4018008341cdc8008341cdc
	//[2024-08-15T16:07:11] [C3:31:30:30:13:27] (Temp) 21°C (Alarm) 73.88°C (Temp) 21°C (Alarm) 73.88°C (Humidity) 0% (Battery) 100% (GVH5182)
	else if (std::regex_search(Text, std::regex("GVH5183|00008351-0000-1000-8000-00805f9b34fb")))
		rval = ThermometerType::H5183;
	//[2024-08-15T15:58:15] [A4:C1:38:5D:A1:B4] UUIDs: 00008351-0000-1000-8000-00805f9b34fb
	//[2024-08-15T15:58:15] [A4:C1:38:5D:A1:B4] ManufacturerData: *** Meat Thermometer ***  a15d:b401000101e4008b083426480000 'Apple, Inc.' 004c:0215494e54454c4c495f524f434b535f48575075f2ff0c
	//[2024-08-15T15:58:15] [A4:C1:38:5D:A1:B4] (Temp) 21°C (Alarm) 98°C (Humidity) 0% (Battery) 100% (GVH5183)
	else if (std::regex_search(Text, std::regex("GVH5184|00008451-0000-1000-8000-00805f9b34fb")))
		rval = ThermometerType::H5184;
	else if (std::regex_search(Text, std::regex("GVH5055|00005550-0000-1000-8000-00805f9b34fb")))
		rval = ThermometerType::H5055;
	else if (std::regex_search(Text, std::regex("Ruuvi|ruuvi|RUUVI")))
		rval = ThermometerType::RUUVI;
	return(rval);
}
class  Govee_Temp {
public:
	time_t Time;
	std::string WriteTXT(const char seperator = '\t') const;
	std::string WriteCache(void) const;
	std::string WriteConsole(void) const;
	bool ReadCache(const std::string& data);
	bool ReadMSG(const uint16_t Manufacturer, const std::vector<uint8_t>& Data);
	Govee_Temp() : Time(0), Temperature{ 0, 0, 0, 0 }, TemperatureMin{ DBL_MAX, DBL_MAX, DBL_MAX, DBL_MAX }, TemperatureMax{ -DBL_MAX, -DBL_MAX, -DBL_MAX, -DBL_MAX }, Humidity(0), HumidityMin(DBL_MAX), HumidityMax(-DBL_MAX), Battery(INT_MAX), Averages(0), Model(ThermometerType::Unknown) { };
	Govee_Temp(const time_t tim, const double tem, const double hum, const int bat)
	{
		*this = Govee_Temp(); // Set all values to defaults, then overwrite with parameter values
		Time = tim;
		Temperature[0] = tem;
		TemperatureMin[0] = tem;
		TemperatureMax[0] = tem;
		Humidity = hum;
		HumidityMin = hum;
		HumidityMax = hum;
		Battery = bat;
		Averages = 1;
	};
	Govee_Temp(const std::string& data);
	double GetTemperature(const bool Fahrenheit = false, const int index = 0) const { if (Fahrenheit) return((Temperature[index] * 9.0 / 5.0) + 32.0); return(Temperature[index]); };
	double GetTemperatureMin(const bool Fahrenheit = false, const int index = 0) const { if (Fahrenheit) return(std::min(((Temperature[index] * 9.0 / 5.0) + 32.0), ((TemperatureMin[index] * 9.0 / 5.0) + 32.0))); return(std::min(Temperature[index], TemperatureMin[index])); };
	double GetTemperatureMax(const bool Fahrenheit = false, const int index = 0) const { if (Fahrenheit) return(std::max(((Temperature[index] * 9.0 / 5.0) + 32.0), ((TemperatureMax[index] * 9.0 / 5.0) + 32.0))); return(std::max(Temperature[index], TemperatureMax[index])); };
	void SetMinMax(const Govee_Temp& a);
	double GetHumidity(void) const { return(Humidity); };
	double GetHumidityMin(void) const { return(std::min(Humidity, HumidityMin)); };
	double GetHumidityMax(void) const { return(std::max(Humidity, HumidityMax)); };
	double GetPressure(void) const { return(0); };		// Fake pressure value to make it easier to use the same code for Ruuvi and Govee data. Ruuvi has a pressure sensor, but Govee does not.
	double GetPressureMin(void) const { return(0); };	// Fake pressure value to make it easier to use the same code for Ruuvi and Govee data. Ruuvi has a pressure sensor, but Govee does not.
	double GetPressureMax(void) const { return(0); };	// Fake pressure value to make it easier to use the same code for Ruuvi and Govee data. Ruuvi has a pressure sensor, but Govee does not.
	int GetBattery(void) const { return(Battery); };
	int SetBattery(const int newBattery) { int oldBattery = Battery; Battery = newBattery; return(oldBattery); };
	ThermometerType GetModel(void) const { return(Model); };
	const std::string GetModelAsString(void) const { return(ThermometerType2String(Model)); };
	ThermometerType SetModel(const std::string& Name) { ThermometerType rval = Model; Model = String2ThermometerType(Name); return(rval); };
	ThermometerType SetModel(const unsigned short* UUID);
	ThermometerType SetModel(const ThermometerType newModel) { ThermometerType oldModel = Model; Model = newModel; return(oldModel); };
	enum granularity { minute, day, week, month, year };
	void NormalizeTime(granularity type);
	granularity GetTimeGranularity(void) const;
	bool IsValid(void) const { return((Averages > 0) && (Model != ThermometerType::Unknown)); };
	Govee_Temp& operator +=(const Govee_Temp& b);
protected:
	double Temperature[4];
	double TemperatureMin[4];
	double TemperatureMax[4];
	double Humidity;
	double HumidityMin;
	double HumidityMax;
	int Battery;
	int Averages;
	ThermometerType Model;
};
Govee_Temp::Govee_Temp(const std::string & data) // Read data from the Log File
{
	*this = Govee_Temp(); // Set all values to defaults, then overwrite with any values we can read from the data string
	std::istringstream TheLine(data);
	// erase anything not a digit from the start of the line. nulls are occasionally in the log file when the platform crashed during a write to the logfile.
	while (!std::isdigit(TheLine.peek()))
		TheLine.get();
	if (!TheLine.eof()) // Quick check to make sure we didn't have a with only invalid characters
	{
		std::string theDay;
		TheLine >> theDay;
		std::string theHour;
		TheLine >> theHour;
		std::string theDate(theDay + " " + theHour);
		Time = ISO8601totime(theDate);
		TheLine >> Temperature[0];
		TemperatureMin[0] = TemperatureMax[0] = Temperature[0];
		TheLine >> Humidity;
		HumidityMin = HumidityMax = Humidity;
		TheLine >> Battery;
		if (!TheLine.eof())
		{
			int theModel(0);
			TheLine >> theModel;
			switch (theModel)
			{
			case 5181:
				Model = ThermometerType::H5181;
				break;
			case 5182:
				Model = ThermometerType::H5182;
				break;
			case 5183:
				Model = ThermometerType::H5183;
				break;
			case 5184:
				Model = ThermometerType::H5184;
				break;
			case 5055:
				Model = ThermometerType::H5055;
				break;
			default:
				Model = ThermometerType::Unknown;
			}
			unsigned long index = 1;
			while ((!TheLine.eof()) && (index < (sizeof(Temperature) / sizeof(Temperature[0]))))
			{
				TheLine >> Temperature[index];
				TemperatureMin[index] = TemperatureMax[index] = Temperature[index];
				index++;
			}
		}
		time_t timeNow(0);
		time(&timeNow);
		if (Time <= timeNow) // Only validate data from the past.
			Averages = 1;
		// h5074, h5075, h5100, h5179 Temperature Range = -20C to 60C
		// h5103 Temperature Range = 0C to 50C
		if (Temperature[0] < -20)
			Averages = 0; // invalidate the data
	}
}
std::string Govee_Temp::WriteTXT(const char seperator) const
{
	std::ostringstream ssValue;
	ssValue << timeToExcelDate(Time);
	ssValue << seperator << Temperature[0];
	ssValue << seperator << Humidity;
	ssValue << seperator << Battery;
	if (Model == ThermometerType::H5181)
	{
		ssValue << seperator << 5181;
		ssValue << seperator << Temperature[1];
	}
	if (Model == ThermometerType::H5182)
	{
		ssValue << seperator << 5182;
		ssValue << seperator << Temperature[1];
		ssValue << seperator << Temperature[2];
		ssValue << seperator << Temperature[3];
	}
	if (Model == ThermometerType::H5183)
	{
		ssValue << seperator << 5183;
		ssValue << seperator << Temperature[1];
	}
	if (Model == ThermometerType::H5184)
	{
		ssValue << seperator << 5184;
		ssValue << seperator << Temperature[1];
		ssValue << seperator << Temperature[2];
		ssValue << seperator << Temperature[3];
	}
	if (Model == ThermometerType::H5055)
	{
		ssValue << seperator << 5055;
		ssValue << seperator << Temperature[1];
		ssValue << seperator << Temperature[2];
		ssValue << seperator << Temperature[3];
	}
	return(ssValue.str());
}
std::string Govee_Temp::WriteCache(void) const
{
	std::ostringstream ssValue;
	ssValue << Time;
	for (auto a : Temperature)
		ssValue << "\t" << a;
	for (auto a : TemperatureMin)
		ssValue << "\t" << a;
	for (auto a : TemperatureMax)
		ssValue << "\t" << a;
	ssValue << "\t" << Humidity;
	ssValue << "\t" << HumidityMin;
	ssValue << "\t" << HumidityMax;
	ssValue << "\t" << Battery;
	ssValue << "\t" << Averages;
	ssValue << "\t" << GetModelAsString();
	return(ssValue.str());
}
std::string Govee_Temp::WriteConsole(void) const
{
	std::ostringstream ssValue;
	ssValue << "(Temp) " << std::setw(4) << std::dec << std::fixed << std::setprecision(1) << GetTemperature() << "\u00B0" << "C";
	if ((Model == ThermometerType::H5182) || (Model == ThermometerType::H5184) || (Model == ThermometerType::H5055))
	{
		ssValue << " (Alarm) " << GetTemperature(false, 1) << "\u00B0" << "C";
		ssValue << " (Temp) " << GetTemperature(false, 2) << "\u00B0" << "C";
		ssValue << " (Alarm) " << GetTemperature(false, 3) << "\u00B0" << "C";
	}
	if (Model == ThermometerType::H5183)
		ssValue << " (Alarm) " << GetTemperature(false, 1) << "\u00B0" << "C";
	if (!((Model == ThermometerType::H5111) || (Model == ThermometerType::H5183) || (Model == ThermometerType::H5182) || (Model == ThermometerType::H5184) || (Model == ThermometerType::H5055)))
		ssValue << " (Humidity) " << std::setw(5) << std::right << GetHumidity() << std::left << "%";
	ssValue << " (Battery) " << std::setw(3) << std::right << std::setprecision(0) << GetBattery() << std::left << "%";
	ssValue << " " << GetModelAsString();
	return(ssValue.str());
}
bool Govee_Temp::ReadCache(const std::string& data)
{
	bool rval = false;
	std::istringstream ssValue(data);
	ssValue >> Time;
	for (auto & a : Temperature)
		ssValue >> a;
	for (auto & a : TemperatureMin)
		ssValue >> a;
	for (auto & a : TemperatureMax)
		ssValue >> a;
	ssValue >> Humidity;
	ssValue >> HumidityMin;
	ssValue >> HumidityMax;
	ssValue >> Battery;
	ssValue >> Averages;
	return(rval);
}
ThermometerType Govee_Temp::SetModel(const unsigned short* UUID)
{
	ThermometerType rval = Model;
	// 88EC could be either GVH5075_ or GVH5174_
	if (0x8151 == *UUID)
		Model = ThermometerType::H5181;
	else if (0x8251 == *UUID)
		Model = ThermometerType::H5182;
	else if (0x8351 == *UUID)
		Model = ThermometerType::H5183;
	else if (0x8451 == *UUID)
		Model = ThermometerType::H5184;
	else if (0x5550 == *UUID)
		Model = ThermometerType::H5055;
	return(rval);
}
bool Govee_Temp::ReadMSG(const uint16_t Manufacturer, const std::vector<uint8_t>& Data)  // Decode data from the BlueZ DBus interface
{
	if ((Manufacturer == 0xec88) && (Data.size() == 7))// Govee_H5074_xxxx
	{
		if (Model == ThermometerType::Unknown)
			Model = ThermometerType::H5074;
		//[2024-08-12T22:53:41] [E3:5E:CC:21:5C:0F] Name: Govee_H5074_5C0F
		//[2024-08-12T22:53:41] [E3:5E:CC:21:5C:0F] ManufacturerData:  ec88:00f8099f1c6402
		//[2024-08-12T22:53:41] [E3:5E:CC:21:5C:0F] (Temp) 25.52°C (Humidity) 73.27% (Battery) 100% (GVH5074) 
		short iTemp = short(Data[2]) << 8 | short(Data[1]);
		int iHumidity = int(Data[4]) << 8 | int(Data[3]);
		Temperature[0] = float(iTemp) / 100.0;
		Humidity = float(iHumidity) / 100.0;
		Battery = int(Data[5]);
		// manual declares working temperature of -20c to +60c, but the app records temperatures lower than that.
		//if ((Temperature[0] > -20) && (Temperature[0] < 60))
			Averages = 1;
		time(&Time);
		TemperatureMin[0] = TemperatureMax[0] = Temperature[0];	//HACK: make sure that these values are set
	}
	else if ((Manufacturer == 0xec88) && (Data.size() == 6))// GVH5075_xxxx
	{
		if (Model == ThermometerType::Unknown)
			Model = ThermometerType::H5075;
		//[2024-08-12T23:09:07] [A4:C1:38:37:BC:AE] Name: GVH5075_BCAE
		//[2024-08-12T23:09:07] [A4:C1:38:37:BC:AE] ManufacturerData:  ec88:000418876100 004c:0215494e54454c4c495f524f434b535f48575075f2ffc2
		//[2024-08-12T23:09:07] [A4:C1:38:37:BC:AE] (Temp) 26.8°C (Humidity) 42.3% (Battery) 97% (GVH5075)
		int iTemp = int(Data[1]) << 16 | int(Data[2]) << 8 | int(Data[3]);
		bool bNegative = iTemp & 0x800000;	// check sign bit
		iTemp = iTemp & 0x7ffff;			// mask off sign bit
		Temperature[0] = float(iTemp / 1000) / 10.0; // issue #49 fix. 
		// After converting the hexadecimal number into decimal the first three digits are the 
		// temperature and the last three digits are the humidity.So "03519e" converts to "217502" 
		// which means 21.7 °C and 50.2 % humidity without any rounding.
		if (bNegative)						// apply sign bit
			Temperature[0] = -1.0 * Temperature[0];
		Humidity = float(iTemp % 1000) / 10.0;
		Battery = int(Data[4]);
		//if ((Temperature[0] > -20) && (Temperature[0] < 60))
			Averages = 1;
		time(&Time);
		TemperatureMin[0] = TemperatureMax[0] = Temperature[0];	//HACK: make sure that these values are set
	}
	else if ((Manufacturer == 0x0001) && (Data.size() == 6))// GVH5177_xxxx or GVH5174_xxxx or GVH5100_xxxx
	{
		// This is a guess based on the H5075 3 byte encoding
		// It appears that the H5174 uses the exact same data format as the H5177, with the difference being the broadcast name starting with GVH5174_
		//[2024-08-13T00:09:15] [A4:C1:38:0D:3B:10] Name: GVH5177_3B10
		//[2024-08-13T00:09:15] [A4:C1:38:0D:3B:10] ManufacturerData: 0001:010104245d54 004c:0215494e54454c4c495f524f434b535f48575177f2ffc2
		//[2024-08-13T00:09:15] [A4:C1:38:0D:3B:10] (Temp) 27.1453°C (Humidity) 45.3% (Battery) 84% (GVH5177)
		int iTemp = int(Data[2]) << 16 | int(Data[3]) << 8 | int(Data[4]);
		bool bNegative = iTemp & 0x800000;	// check sign bit
		iTemp = iTemp & 0x7ffff;			// mask off sign bit
		Temperature[0] = float(iTemp / 1000) / 10.0; // issue #116 fix. 
		Humidity = float(iTemp % 1000) / 10.0;
		if (bNegative)						// apply sign bit
			Temperature[0] = -1.0 * Temperature[0];
		Battery = int(Data[5]);
		//if ((Temperature[0] > -20) && (Temperature[0] < 60))
			Averages = 1;
		time(&Time);
		TemperatureMin[0] = TemperatureMax[0] = Temperature[0];	//HACK: make sure that these values are set
	}
	else if ((Manufacturer == 0x0001) && (Data.size() == 8))// GV5111xxxx
	{
		// [2026-04-21T09:09:02] [DD:42:03:06:4D:36] ManufacturerData: 0001:01010332c0640000 (Temp) 21.0°C (Battery) 100% (GVH5111)
		int iTemp = int(Data[2]) << 16 | int(Data[3]) << 8 | int(Data[4]);
		bool bNegative = iTemp & 0x800000;	// check sign bit
		iTemp = iTemp & 0x7ffff;			// mask off sign bit
		Temperature[0] = float(iTemp) / 10000.0;
		if (bNegative)						// apply sign bit
			Temperature[0] = -1.0 * Temperature[0];
		Battery = int(Data[5]);
		Averages = 1;
		time(&Time);
		TemperatureMin[0] = TemperatureMax[0] = Temperature[0];	//HACK: make sure that these values are set
	}
	else if ((Manufacturer == 0xec88) && (Data.size() == 9)) // Govee_H5179
	{
		if (Model == ThermometerType::Unknown)
			Model = ThermometerType::H5179;
		// This is from data provided in https://github.com/wcbonner/GoveeBTTempLogger/issues/36
		// 0188EC00 0101 0A0A B018 64 (Temp) 25.7°C (Humidity) 63.2% (Battery) 100% (GVH5179)
		// 2 3 4 5  6 7  8 9  1011 12
		short iTemp = short(Data[5]) << 8 | short(Data[4]);
		int iHumidity = int(Data[7]) << 8 | int(Data[6]);
		Temperature[0] = float(iTemp) / 100.0;
		Humidity = float(iHumidity) / 100.0;
		Battery = int(Data[8]);
		//if ((Temperature[0] > -20) && (Temperature[0] < 60))
			Averages = 1;
		time(&Time);
		TemperatureMin[0] = TemperatureMax[0] = Temperature[0];	//HACK: make sure that these values are set
	}
	else if (0x004c != Manufacturer) // Ignore 'Apple, Inc.'
	{
		if (Data.size() == 14)	// I'm not checking the Manufacturer data because it appears to be part of the Bluetooth Address on this device
		{
			// Govee Bluetooth Wireless Meat Thermometer, Digital Grill Thermometer with 1 Probe, 230ft Remote Temperature Monitor, Smart Kitchen Cooking Thermometer, Alert Notifications for BBQ, Oven, Smoker, Cakes
			// https://www.amazon.com/gp/product/B092ZTD96V
			// The probe measuring range is 0° to 300°C /32° to 572°F.
			//[2024-08-14T16:43:01] [A4:C1:38:5D:A1:B4] ManufacturerData: a15d:b401000101e4008b09c426480000 004c:0215494e54454c4c495f524f434b535f48575075f2ff0c
			//[2024-08-14T16:43:01] [A4:C1:38:5D:A1:B4] (Temp) 25°C (Alarm) 98°C (Humidity) 0% (Battery) 100% (GVH5183)
			short iTemp = short(Data[8]) << 8 | short(Data[9]);
			Temperature[0] = float(iTemp) / 100.0;
			iTemp = short(Data[10]) << 8 | short(Data[11]);
			Temperature[1] = float(iTemp) / 100.0; // This appears to be the alarm temperature.
			Humidity = 0;
			Battery = int(Data[5] & 0x7F);
			Averages = 1;
			time(&Time);
			for (unsigned long index = 0; index < (sizeof(Temperature) / sizeof(Temperature[0])); index++)
				TemperatureMin[index] = TemperatureMax[index] = Temperature[index];	//HACK: make sure that these values are set
		}
		else if (Data.size() == 17)	// I'm not checking the Manufacturer data because it appears to be part of the Bluetooth Address on this device
		{
			// Govee Bluetooth Meat Thermometer, 230ft Range Wireless Grill Thermometer Remote Monitor with Temperature Probe Digital Grilling Thermometer with Smart Alerts for Smoker , Cooking, BBQ, Kitchen, Oven
			// https://www.amazon.com/gp/product/B094N2FX9P
			// If the probe is not connected to the device, the temperature data is set to FFFF.
			// If the alarm is not set for the probe, the data is set to FFFF.
			//[2024-08-14T17:47:34] [C3:31:30:30:13:27] ManufacturerData: 1330:2701000101e4018008341cdc8008341cdc 004c:0215494e54454c4c495f524f434b535f48575075f2ff0c
			//[2024-08-14T17:47:34] [C3:31:30:30:13:27] (Temp) 21°C (Alarm) 73.88°C (Temp) 21°C (Alarm) 73.88°C (Humidity) 0% (Battery) 100% (GVH5182)

			// The H5184 seems to use this same data format, and alternates sending probes 1-2 and 3-4. 
			// I've not figured out how to recognize which set of probes are currently being sent.
			// it may be a single bit in byte 12.
			//wim@WimPi4:~ $ ~/GoveeBTTempLogger/build/goveebttemplogger -v 2 | grep CF\:32\:32\:36\:4F\:62
			// Alarms set to 60, 71, 49, and 93                                0  1 2 3 4  5  6 7  8 9  0 1  2  3 4  5 6
			//[2024-08-15T03:08:39] [CF:32:32:36:4F:62] ManufacturerData: 4f36:62 01000101 64 0180 0834 1770 89 0898 1bbc
			//[2024-08-15T03:08:39] [CF:32:32:36:4F:62] (Temp) 21°C (Alarm) 60°C (Temp) 22°C (Alarm) 71°C (Battery) 100% (GVH5182)
			//[2024-08-15T03:08:40] [CF:32:32:36:4F:62] ManufacturerData: 4f36:62 01000101 64 028a 0834 1324 8c 0898 2454
			//[2024-08-15T03:08:40] [CF:32:32:36:4F:62] (Temp) 21°C (Alarm) 49°C (Temp) 22°C (Alarm) 93°C (Battery) 100% (GVH5182)
			//[2024-08-15T03:08:41] [CF:32:32:36:4F:62] ManufacturerData: 4f36:62 01000101 64 0180 0834 1770 89 0898 1bbc 004c:0215494e54454c4c495f524f434b535f48575075f2ff0c
			//[2024-08-15T03:08:41] [CF:32:32:36:4F:62] (Temp) 21°C (Alarm) 60°C (Temp) 22°C (Alarm) 71°C (Battery) 100% (GVH5182)
			//[2024-08-15T03:08:42] [CF:32:32:36:4F:62] ManufacturerData: 4f36:62 01000101 64 028a 0834 1324 8c 0898 2454
			//[2024-08-15T03:08:42] [CF:32:32:36:4F:62] (Temp) 21°C (Alarm) 49°C (Temp) 22°C (Alarm) 93°C (Battery) 100% (GVH5182)

			short iTemp = short(Data[8]) << 8 | short(Data[9]);	// Probe 1 Temperature
			Temperature[0] = float(iTemp) / 100.0;
			iTemp = short(Data[10]) << 8 | short(Data[11]);		// Probe 1 Alarm Temperature
			Temperature[1] = float(iTemp) / 100.0;
			iTemp = short(Data[13]) << 8 | short(Data[14]);		// Probe 2 Temperature
			Temperature[2] = float(iTemp) / 100.0;
			iTemp = short(Data[15]) << 8 | short(Data[16]);		// Probe 2 Alarm Temperature
			Temperature[3] = float(iTemp) / 100.0;
			Humidity = 0;
			Battery = int(Data[5] & 0x7f);
			Averages = 1;
			time(&Time);
			for (unsigned long index = 0; index < (sizeof(Temperature) / sizeof(Temperature[0])); index++)
				TemperatureMin[index] = TemperatureMax[index] = Temperature[index];	//HACK: make sure that these values are set
		}
		else if (Data.size() == 20)	// I'm not checking the Manufacturer data because it appears to be part of the Bluetooth Address on this device
		{
			// GVH 5055 sample data
			//[                   ] [A4:C1:38:85:8B:A4] UUIDs: 00005550-0000-1000-8000-00805f9b34fb
			//alarms set at 0x31, 0x36, 0x3c, 0x42, 0x4d, 0x5d
			//                                                                  0  1 2  3 4  5 6  7 8  9 0  1  2 3  4 5  6 7  8 9
			// probe 1
			// [                   ] [A4:C1:38:85:8B:A4] ManufacturerData: 8b85:a4 0064 0100 1a00 ffff 3100 01 ffff ffff 3600 0000
			// probe 2
			// [                   ] [A4:C1:38:85:8B:A4] ManufacturerData: 8b85:a4 0064 0200 ffff ffff 3100 01 1b00 ffff 3600 0000
			// probe 3
			// [                   ] [A4:C1:38:85:8B:A4] ManufacturerData: 8b85:a4 0064 4400 1a00 ffff 3c00 00 ffff ffff 4200 0000
			// probe 4
			// [                   ] [A4:C1:38:85:8B:A4] ManufacturerData: 8b85:a4 0064 4800 ffff ffff 3c00 00 1a00 ffff 4200 0000
			// probe 5
			// [                   ] [A4:C1:38:85:8B:A4] ManufacturerData: 8b85:a4 0064 9000 1a00 ffff 4d00 0c ffff ffff 5d00 0000
			// probe 6
			// [                   ] [A4:C1:38:85:8B:A4] ManufacturerData: 8b85:a4 0064 a000 ffff ffff 4d00 0c 1900 ffff 5d00 0000
			// It's possible that Byte 11 indicates which probe data is being sent, 0x01:1-2, 0x00:3-4, 0x0c:5-6
			//if (Data[11] == 0x01)
			{
				short iTemp = short(Data[6]) << 8 | short(Data[5]);	// Probe 1 Temperature
				Temperature[0] = float(iTemp);
				iTemp = short(Data[8]) << 8 | short(Data[7]);		// Probe 1 Low Alarm Temperature
				iTemp = short(Data[10]) << 8 | short(Data[9]);		// Probe 1 High Alarm Temperature
				Temperature[1] = float(iTemp);
				iTemp = short(Data[13]) << 8 | short(Data[12]);		// Probe 2 Temperature
				Temperature[2] = float(iTemp);
				iTemp = short(Data[15]) << 8 | short(Data[14]);		// Probe 2 Low Alarm Temperature
				iTemp = short(Data[17]) << 8 | short(Data[16]);		// Probe 2 High Alarm Temperature
				Temperature[3] = float(iTemp);

				Humidity = 0;
				Battery = int(Data[2]);
				Averages = 1;
				time(&Time);
				for (unsigned long index = 0; index < (sizeof(Temperature) / sizeof(Temperature[0])); index++)
					TemperatureMin[index] = TemperatureMax[index] = Temperature[index];	//HACK: make sure that these values are set
			}
		}
	}
	return(IsValid());
}
void Govee_Temp::SetMinMax(const Govee_Temp& a)
{
	for (unsigned long index = 0; index < (sizeof(Temperature) / sizeof(Temperature[0])); index++)
	{
		TemperatureMin[index] = TemperatureMin[index] < Temperature[index] ? TemperatureMin[index] : Temperature[index];
		TemperatureMax[index] = TemperatureMax[index] > Temperature[index] ? TemperatureMax[index] : Temperature[index];

		TemperatureMin[index] = TemperatureMin[index] < a.TemperatureMin[index] ? TemperatureMin[index] : a.TemperatureMin[index];
		TemperatureMax[index] = TemperatureMax[index] > a.TemperatureMax[index] ? TemperatureMax[index] : a.TemperatureMax[index];
	}
	HumidityMin = HumidityMin < Humidity ? HumidityMin : Humidity;
	HumidityMax = HumidityMax > Humidity ? HumidityMax : Humidity;

	HumidityMin = HumidityMin < a.HumidityMin ? HumidityMin : a.HumidityMin;
	HumidityMax = HumidityMax > a.HumidityMax ? HumidityMax : a.HumidityMax;
}
void Govee_Temp::NormalizeTime(granularity type)
{
	if (type == day)
		Time = (Time / DAY_SAMPLE) * DAY_SAMPLE;
	else if (type == week)
		Time = (Time / WEEK_SAMPLE) * WEEK_SAMPLE;
	else if (type == month)
		Time = (Time / MONTH_SAMPLE) * MONTH_SAMPLE;
	else if (type == year)
	{
		struct tm UTC;
		if (0 != localtime_r(&Time, &UTC))
		{
			UTC.tm_hour = 0;
			UTC.tm_min = 0;
			UTC.tm_sec = 0;
			Time = mktime(&UTC);
		}
	}
	else if (type == minute)
	{
		struct tm UTC;
		if (0 != localtime_r(&Time, &UTC))
		{
			UTC.tm_sec = 0;
			Time = mktime(&UTC);
		}
	}
}
Govee_Temp::granularity Govee_Temp::GetTimeGranularity(void) const
{
	granularity rval = granularity::day;
	struct tm UTC;
	if (0 != localtime_r(&Time, &UTC))
	{
		//if (((UTC.tm_hour == 0) && (UTC.tm_min == 0)) || ((UTC.tm_hour == 23) && (UTC.tm_min == 0) && (UTC.tm_isdst == 1)))
		if ((UTC.tm_hour == 0) && (UTC.tm_min == 0))
				rval = granularity::year;
		else if ((UTC.tm_hour % 2 == 0) && (UTC.tm_min == 0))
			rval = granularity::month;
		else if ((UTC.tm_min == 0) || (UTC.tm_min == 30))
			rval = granularity::week;
	}
	return(rval);
}
Govee_Temp& Govee_Temp::operator +=(const Govee_Temp& b)
{
	if (b.IsValid())
	{
		Time = std::max(Time, b.Time); // Use the maximum time (newest time)
		for (unsigned long index = 0; index < (sizeof(Temperature) / sizeof(Temperature[0])); index++)
		{
			Temperature[index] = ((Temperature[index] * Averages) + (b.Temperature[index] * b.Averages)) / (Averages + b.Averages);
			TemperatureMin[index] = std::min(std::min(Temperature[index], TemperatureMin[index]), b.TemperatureMin[index]);
			TemperatureMax[index] = std::max(std::max(Temperature[index], TemperatureMax[index]), b.TemperatureMax[index]);
		}
		Humidity = ((Humidity * Averages) + (b.Humidity * b.Averages)) / (Averages + b.Averages);
		HumidityMin = std::min(std::min(Humidity, HumidityMin), b.HumidityMin);
		HumidityMax = std::max(std::max(Humidity, HumidityMax), b.HumidityMax);
		Battery = std::min(Battery, b.Battery);
		Averages += b.Averages; // existing average + new average
		Model = b.Model; // This is important in case "a" was initialized but not valid
	}
	return(*this);
}
class Govee_Device : public Govee_Temp {
public:
	enum class ConnectionState { 
		Disconnected, 
		StartConnect, Connecting, 
		//Connected,
		StartNotify, Notifying, 
		//Notified,
		SendTX1, SendingTX1, 
		//RecievedRX1,
		SendTX2, SendingTX2, 
		//RecievedRX2,
		StartDownloading, Downloading, 
		Disconnect
	};
	Govee_Device() : 
		State(ConnectionState::Disconnected), 
		Connectable(false),
		MACAddress({ 0 }),
		Name(""), 
		SerialNumber(0),
		LastDownload(0),
		bdaddr_type(LE_PUBLIC_ADDRESS)
	{};
	//Govee_Device(const std::string& data);
	std::string WriteConsole(void) const;
	ConnectionState GetState(void) const { return(State); }
	ConnectionState NextState(void);
	ConnectionState SetState(ConnectionState value) { auto oldState = State; State = value; return(oldState); }
	ConnectionState ResetState(void) { auto oldState = State; State = ConnectionState::Disconnected; return(oldState); }
	bool GetConnectable(void) const { return(Connectable); }
	bool SetConnectable(bool value) { auto oldValue = Connectable; Connectable = value; return(oldValue); }
	bool IsEncrypted(void) const { return(bluez_Characteristics.find("00010203-0405-0607-0809-0a0b0c0d2b10") != bluez_Characteristics.end()); }
	std::string GetFirmwareVersion(void) const { return(FirmwareVersion); }
	std::string SetFirmwareVersion(const std::string& value) { auto oldValue = FirmwareVersion; FirmwareVersion = value; return(oldValue); }
	std::string GetHardwareVersion(void) const { return(HardwareVersion); }
	std::string SetHardwareVersion(const std::string& value) { auto oldValue = HardwareVersion; HardwareVersion = value; return(oldValue); }
	std::string GetName(void) const { return(Name); }
	std::string SetName(const std::string& value) { auto oldValue = Name; Name = value; return(oldValue); }
	bdaddr_t GetMACAddress(void) const { return(MACAddress); }
	bdaddr_t SetMACAddress(const bdaddr_t& value) { auto oldValue = MACAddress; MACAddress = value; return(oldValue); }
	unsigned short GetSerialNumber(void) const { return(SerialNumber); }
	unsigned short SetSerialNumber(unsigned short value) { auto oldValue = SerialNumber; SerialNumber = value; return(oldValue); }
	time_t GetLastDownload(void) const { return(LastDownload); }
	time_t SetLastDownload(time_t value) { auto oldValue = LastDownload; LastDownload = value; return(oldValue); }
	const Govee_Temp GetLastReading(void) const { return(*this); }
	Govee_Device& SetLastReading(const Govee_Temp& b) { Govee_Temp::operator=(b); return *this; }
	std::array<uint8_t, 16> GetSessionKey(void) const { return(SessionKey); }
	std::array<uint8_t, 16> SetSessionKey(const std::array<uint8_t, 16>& value) { auto oldValue = SessionKey; SessionKey = value; return(oldValue); }
	std::map<std::string, std::string> bluez_Characteristics;
	uint8_t GetBDAddrType(void) const { return(bdaddr_type); }
	uint8_t SetBDAddrType(uint8_t value) { auto oldValue = bdaddr_type; bdaddr_type = value; return(oldValue); }
protected:
	std::string Name;
	ConnectionState State;
	bool Connectable;
	std::array<uint8_t, 16> SessionKey;
	std::string FirmwareVersion;
	std::string HardwareVersion;
	bdaddr_t MACAddress;
	unsigned short SerialNumber;
	time_t LastDownload;
	uint8_t bdaddr_type;
};
Govee_Device::ConnectionState Govee_Device::NextState(void)
{
	ConnectionState oldState = State;
	switch (State)
	{
	case ConnectionState::Disconnected:
		State = ConnectionState::StartConnect;
		break;
	case ConnectionState::StartConnect:
		State = ConnectionState::Connecting;
		break;
	case ConnectionState::Connecting:
		State = ConnectionState::StartNotify;
		break;
	case ConnectionState::StartNotify:
		State = ConnectionState::Notifying;
		break;
	case ConnectionState::Notifying:
		if (IsEncrypted())
			State = ConnectionState::SendTX1;
		else
			State = ConnectionState::StartDownloading;
		break;
	case ConnectionState::SendTX1:
		State = ConnectionState::SendingTX1;
		break;
	case ConnectionState::SendingTX1:
		State = ConnectionState::SendTX2;
		break;
	case ConnectionState::SendTX2:
		State = ConnectionState::SendingTX2;
		break;
	case ConnectionState::SendingTX2:
		State = ConnectionState::StartDownloading;
		break;
	case ConnectionState::StartDownloading:
		State = ConnectionState::Downloading;
		break;
	case ConnectionState::Downloading:
		State = ConnectionState::Disconnect;
		break;
	default:
		State = ConnectionState::Disconnected;
		break;
	}
	return(oldState);
}
std::string Govee_Device::WriteConsole(void) const
{
	std::ostringstream oss;
	oss << "(State:";
	switch (State)
	{
	case ConnectionState::Disconnected:
		oss << "Disconnected)";
		break;
	case ConnectionState::StartConnect:
		oss << "StartConnect)";
		break;
	case ConnectionState::Connecting:
		oss << "Connecting)";
		break;
	case ConnectionState::StartNotify:
		oss << "StartNotify)";
		break;
	case ConnectionState::Notifying:
		oss << "Notifying)";
		break;
	case ConnectionState::SendTX1:
		oss << "SendTX1)";
		break;
	case ConnectionState::SendingTX1:
		oss << "SendingTX1)";
		break;
	case ConnectionState::SendTX2:
		oss << "SendTX2)";
		break;
	case ConnectionState::SendingTX2:
		oss << "SendingTX2)";
		break;
	case ConnectionState::StartDownloading:
		oss << "StartDownloading)";
		break;
	case ConnectionState::Downloading:
		oss << "Downloading)";
		break;
	case ConnectionState::Disconnect:
		oss << "Disconnect)";
		break;
	default:
		oss << "Unknown)";
		break;
	}
	if (Name.empty() == false)
		oss << " (Name:" << Name << ")";
	if (FirmwareVersion.empty() == false)
		oss << " (FW:" << FirmwareVersion << ")";
	if (HardwareVersion.empty() == false)
		oss << " (HW:" << HardwareVersion << ")";
	return(oss.str());
}
/////////////////////////////////////////////////////////////////////////////
// The following operator was required so I could use the std::map<> to use BlueTooth Addresses as the key
bool operator <(const bdaddr_t& a, const bdaddr_t& b)
{
	unsigned long long A = a.b[5];
	A = A << 8 | a.b[4];
	A = A << 8 | a.b[3];
	A = A << 8 | a.b[2];
	A = A << 8 | a.b[1];
	A = A << 8 | a.b[0];
	unsigned long long B = b.b[5];
	B = B << 8 | b.b[4];
	B = B << 8 | b.b[3];
	B = B << 8 | b.b[2];
	B = B << 8 | b.b[1];
	B = B << 8 | b.b[0];
	return(A < B);
}
bool operator ==(const bdaddr_t& a, const bdaddr_t& b)
{
	unsigned long long A = a.b[5];
	A = A << 8 | a.b[4];
	A = A << 8 | a.b[3];
	A = A << 8 | a.b[2];
	A = A << 8 | a.b[1];
	A = A << 8 | a.b[0];
	unsigned long long B = b.b[5];
	B = B << 8 | b.b[4];
	B = B << 8 | b.b[3];
	B = B << 8 | b.b[2];
	B = B << 8 | b.b[1];
	B = B << 8 | b.b[0];
	return(A == B);
}
bool operator !=(const bdaddr_t& a, const bdaddr_t& b)
{
	unsigned long long A = a.b[5];
	A = A << 8 | a.b[4];
	A = A << 8 | a.b[3];
	A = A << 8 | a.b[2];
	A = A << 8 | a.b[1];
	A = A << 8 | a.b[0];
	unsigned long long B = b.b[5];
	B = B << 8 | b.b[4];
	B = B << 8 | b.b[3];
	B = B << 8 | b.b[2];
	B = B << 8 | b.b[1];
	B = B << 8 | b.b[0];
	return(A != B);
}/////////////////////////////////////////////////////////////////////////////
std::string ba2string(const bdaddr_t& TheBlueToothAddress)
{
	std::ostringstream oss;
	for (auto i = 5; i >= 0; i--)
	{
		oss << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << static_cast<int>(TheBlueToothAddress.b[i]);
		if (i > 0)
			oss << ":";
	}
	return (oss.str());
}
const std::regex BluetoothAddressRegex("((([[:xdigit:]]{2}:){5}))[[:xdigit:]]{2}");
bdaddr_t string2ba(const std::string& TheBlueToothAddressString)
{
	bdaddr_t TheBlueToothAddress({ 0 });
	if (TheBlueToothAddressString.length() == 12)
	{
		std::string ssBTAddress(TheBlueToothAddressString);
		for (auto index = ssBTAddress.length() - 2; index > 0; index -= 2)
			ssBTAddress.insert(index, ":");
		TheBlueToothAddress = string2ba(ssBTAddress);	// Recursive call
	}
	else if (std::regex_match(TheBlueToothAddressString, BluetoothAddressRegex))
	{
		std::stringstream ss(TheBlueToothAddressString);
		std::string byteString;
		int index(5);
		// Because I've verified the string format with regex I can safely run this loop knowing it'll get 6 bytes
		while (std::getline(ss, byteString, ':'))
			TheBlueToothAddress.b[index--] = static_cast<uint8_t>(std::stoi(byteString, nullptr, 16));
	}
	return(TheBlueToothAddress);
}
/////////////////////////////////////////////////////////////////////////////
class Ruuvi_Temp {
public:
	time_t Time;
	Ruuvi_Temp() : Time(0), Temperature((short)0x8000), Humidity((unsigned short)0xFFFF), Pressure((unsigned short)0xFFFF), AccelerationX((short)0x8000), AccelerationY((short)0x8000), AccelerationZ((short)0x8000), Battery((unsigned short)0x7FF), TXPower((unsigned short)0x1F), MovementCounter((uint8_t)0xFF), MeasurementSequenceNumber((unsigned short)0xFFFF), BluetoothAddress({ 0 }), Averages(0), TemperatureMin(SHRT_MAX), TemperatureMax(SHRT_MIN), HumidityMin(USHRT_MAX), HumidityMax(0), PressureMin(USHRT_MAX), PressureMax(0), Model(ThermometerType::RUUVI) {};
	Ruuvi_Temp(const std::string& data);
	Ruuvi_Temp(const uint8_t data[], const bdaddr_t theBluetoothAddress);
	std::string WriteTXT(const char seperator = '\t') const;
	std::string WriteConsole(bool showTime = false) const;
	std::string WriteCache(void) const;
	bool ReadCache(const std::string& data);
	bool ReadMSG(const uint16_t Manufacturer, const std::vector<uint8_t>& Data);
	void SetMinMax(const Ruuvi_Temp& a);
	double GetTemperature(const bool Fahrenheit = false, const int index = 0) const { if (Fahrenheit) return((Temperature * 0.005 * 9.0 / 5.0) + 32.0); return((Temperature>>1)/100.0); };
	double GetTemperatureMin(const bool Fahrenheit = false, const int index = 0) const { if (Fahrenheit) return(std::min(((Temperature * 0.005 * 9.0 / 5.0) + 32.0), ((TemperatureMin * 0.005 * 9.0 / 5.0) + 32.0))); return(std::min(Temperature * 0.005, TemperatureMin * 0.005)); };
	double GetTemperatureMax(const bool Fahrenheit = false, const int index = 0) const { if (Fahrenheit) return(std::max(((Temperature * 0.005 * 9.0 / 5.0) + 32.0), ((TemperatureMax * 0.005 * 9.0 / 5.0) + 32.0))); return(std::max(Temperature * 0.005, TemperatureMax * 0.005)); };
	double GetHumidity(void) const { return((Humidity>>2)/100.0); };
	double GetHumidityMin(void) const { return(std::min(Humidity * 0.0025, HumidityMin * 0.0025)); };
	double GetHumidityMax(void) const { return(std::max(Humidity * 0.0025, HumidityMax * 0.0025)); };
	double GetPressure(void) const { return((Pressure + 50000.0) / 100.0); };
	double GetPressureMin(void) const { return(std::min((Pressure + 50000.0) / 100.0, (PressureMin + 50000.0) / 100.0)); };
	double GetPressureMax(void) const { return(std::max((Pressure + 50000.0) / 100.0, (PressureMax + 50000.0) / 100.0)); };
	double GetBattery(void) const { return(double(Battery) / 20.0 ); };
	double SetBattery(const double newBattery) { unsigned short oldBattery = Battery;  Battery = (newBattery * 20.0); return(double(oldBattery) / 20.0); };
	double GetTXPower(void) const { return((TXPower * 2) - 40); };
	double GetAccelerationX(void) const { return(AccelerationX/1000.0); };
	double GetAccelerationY(void) const { return(AccelerationY/1000.0); };
	double GetAccelerationZ(void) const { return(AccelerationZ/1000.0); };
	ThermometerType GetModel(void) const { return(Model); };
	ThermometerType SetModel(const std::string& Name) { ThermometerType rval = Model; Model = String2ThermometerType(Name); return(rval); };
	ThermometerType SetModel(const ThermometerType newModel) { ThermometerType oldModel = Model; Model = newModel; return(oldModel); };
	enum granularity { minute, day, week, month, year };
	void NormalizeTime(granularity type);
	granularity GetTimeGranularity(void) const;
	bool IsValid(void) const { return((Averages > 0)); };
	Ruuvi_Temp& operator +=(const Ruuvi_Temp& b);
protected:
	short Temperature; // Temperature in 0.005 degrees
	unsigned short Humidity; // Humidity (16bit unsigned) in 0.0025% (0-163.83% range, though realistically 0-100%)
	unsigned short Pressure; // Pressure (16bit unsigned) in 1 Pa units, with offset of -50 000 Pa
	short AccelerationX; // Acceleration in X axis
	short AccelerationY; // Acceleration in Y axis
	short AccelerationZ; // Acceleration in Z axis
	unsigned short Battery; // Power info (11+5bit unsigned), first 11 bits is the battery voltage above 1.6V, in millivolts (1.6V to 3.646V range). 
	unsigned short TXPower; // Last 5 bits unsigned are the TX power above -40dBm, in 2dBm steps. (-40dBm to +20dBm range)
	uint8_t MovementCounter; // Movement counter (8 bit unsigned), incremented by motion detection interrupts from accelerometer
	unsigned short MeasurementSequenceNumber; // Measurement sequence number (16 bit unsigned), each time a measurement is taken, this is incremented by one, used for measurement de-duplication. Depending on the transmit interval, multiple packets with the same measurements can be sent, and there may be measurements that never were sent.
	bdaddr_t BluetoothAddress;
	// The Min and Max values are used to track the min and max values for each measurement across multiple readings, so that I can report those in the MRTG graphs.
	short TemperatureMin;
	short TemperatureMax;
	unsigned short HumidityMin;
	unsigned short HumidityMax;
	unsigned short PressureMin;
	unsigned short PressureMax;
	ThermometerType Model;
	int Averages;
};
Ruuvi_Temp::Ruuvi_Temp(const std::string& data) // this constructor is used to create a Ruuvi_Temp object from logged data in a file
{
	*this = Ruuvi_Temp();	// Make sure all values are initialized, even if the data is invalid. This allows the IsValid() function to work correctly.
	std::istringstream ssValue(data);
	// erase anything not a digit from the start of the line. nulls are occasionally in the log file when the platform crashed during a write to the logfile.
	while (!std::isdigit(ssValue.peek()))
		ssValue.get();
	if (!ssValue.eof()) // Quick check to make sure we didn't have a with only invalid characters
	{
		std::string theDay;
		ssValue >> theDay;
		std::string theHour;
		ssValue >> theHour;
		std::string theDate(theDay + " " + theHour);
		Time = ISO8601totime(theDate);
		ssValue >> Temperature;
		ssValue >> Humidity;
		ssValue >> Pressure;
		ssValue >> Battery;
		ssValue >> TXPower;
		ssValue >> AccelerationX;
		ssValue >> AccelerationY;
		ssValue >> AccelerationZ;
		ssValue >> MovementCounter;
		ssValue >> MeasurementSequenceNumber;
		std::string TheBlueToothAddressString;
		ssValue >> TheBlueToothAddressString;
		BluetoothAddress = string2ba(TheBlueToothAddressString);
		Model = ThermometerType::RUUVI;
		Averages = 1;
	}
}
Ruuvi_Temp::Ruuvi_Temp(const uint8_t data[], const bdaddr_t theBluetoothAddress) // This constructor is used to create a Ruuvi_Temp object from logged data received from a Ruuvi sensor in connected state
{
	*this = Ruuvi_Temp();	// Make sure all values are initialized, even if the data is invalid. This allows the IsValid() function to work correctly.
	BluetoothAddress = theBluetoothAddress;
	if (data[0] == 0x05)	// Heartbeat
	{
		Temperature = short(data[1]) << 8 | short(data[2]);
		Humidity = int(data[3]) << 8 | int(data[4]);
		Pressure = int(data[5]) << 8 | int(data[6]);
		AccelerationX = short(data[7]) << 8 | short(data[8]);
		AccelerationY = short(data[9]) << 8 | short(data[10]);
		AccelerationZ = short(data[11]) << 8 | short(data[12]);
		Battery = (int(data[13]) << 8 | int(data[14])) >> 5; // Power info (11+5bit unsigned), first 11 bits is the battery voltage above 1.6V, in millivolts (1.6V to 3.646V range).
		TXPower = (int(data[14]) << 8 | int(data[15])) & 0x1F; // Last 5 bits unsigned are the TX power above -40dBm, in 2dBm steps. (-40dBm to +20dBm range)
		MovementCounter = data[16];
		MeasurementSequenceNumber = int(data[17]) << 8 | int(data[18]);
		Model = ThermometerType::RUUVI;
		Averages = 1;
		time(&Time);
	}
	else
		switch (data[1])
		{
		case 0x30: // Temperature
			Time = time_t((data[3] << 24U) | (data[4] << 16U) | (data[5] << 8U) | (data[6]));
			Temperature = ((long(data[7]) << 24U) | (long(data[8]) << 16U) | (long(data[9]) << 8U) | long(data[10])) << 1L;
			Averages = 1;
			break;
		case 0x31: // Humidity
			Time = time_t((data[3] << 24U) | (data[4] << 16U) | (data[5] << 8U) | (data[6]));
			Humidity = ((long(data[7]) << 24U) | (long(data[8]) << 16U) | (long(data[9]) << 8U) | long(data[10])) << 2L;
			Averages = 1;
			break;
		case 0x32: // Pressure
			Time = time_t((data[3] << 24U) | (data[4] << 16U) | (data[5] << 8U) | (data[6]));
			Pressure = ((long(data[7]) << 24U) | (long(data[8]) << 16U) | (long(data[9]) << 8U) | long(data[10])) - 50000L; // Subtract the offset to get the actual pressure
			Averages = 1;
			break;
		}
}
std::string Ruuvi_Temp::WriteTXT(const char seperator) const
{
	std::ostringstream ssValue;
	ssValue << timeToExcelDate(Time);
	ssValue << seperator << Temperature;
	ssValue << seperator << Humidity;
	ssValue << seperator << Pressure;
	ssValue << seperator << Battery;
	ssValue << seperator << TXPower;
	ssValue << seperator << AccelerationX;
	ssValue << seperator << AccelerationY;
	ssValue << seperator << AccelerationZ;
	ssValue << seperator << int(MovementCounter);
	ssValue << seperator << MeasurementSequenceNumber;
	ssValue << seperator << ba2string(BluetoothAddress);
	return(ssValue.str());
}
std::string Ruuvi_Temp::WriteConsole(bool showTime) const
{
	const Ruuvi_Temp InvalidRuuvi;	// Create an invalid Ruuvi_Temp object to use for comparison
	std::ostringstream ssValue;
	if (showTime)
		ssValue << timeToExcelDate(Time);
	if (Temperature != InvalidRuuvi.Temperature)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(Temp) " << std::dec << std::fixed << std::setprecision(1) << GetTemperature() << "\u00B0" << "C";
	}
	if (Humidity != InvalidRuuvi.Humidity)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(Humidity) " << std::dec << std::fixed << std::setprecision(2) << GetHumidity() << std::left << "%";
	}
	if (Pressure != InvalidRuuvi.Pressure)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(Pressure) " << std::dec << std::fixed << std::setprecision(2) << GetPressure() << std::left << " hPa";
	}
	if (Battery != InvalidRuuvi.Battery)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(Battery) " << std::dec << std::fixed << std::setprecision(0) << GetBattery() << std::left << "%";
	}
	if (TXPower != InvalidRuuvi.TXPower)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(TXPower) " << std::dec << std::fixed << std::setprecision(0) << GetTXPower() << std::left << " dBm";
	}
	if (AccelerationX != InvalidRuuvi.AccelerationX)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(AccelerationX) " << std::dec << std::fixed << std::setprecision(3) << GetAccelerationX() << std::left << " g";
	}
	if (AccelerationY != InvalidRuuvi.AccelerationY)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(AccelerationY) " << std::dec << std::fixed << std::setprecision(3) << GetAccelerationY() << std::left << " g";
	}
	if (AccelerationZ != InvalidRuuvi.AccelerationZ)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(AccelerationZ) " << std::dec << std::fixed << std::setprecision(3) << GetAccelerationZ() << std::left << " g";
	}
	if (MovementCounter != InvalidRuuvi.MovementCounter)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(MovementCounter) " << int(MovementCounter);
	}
	if (MeasurementSequenceNumber != InvalidRuuvi.MeasurementSequenceNumber)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(MeasurementSequenceNumber) " << MeasurementSequenceNumber;
	}
	if (BluetoothAddress != InvalidRuuvi.BluetoothAddress)
	{
		if (ssValue.str().empty() == false)
			ssValue << " ";
		ssValue << "(BluetoothAddress) " << ba2string(BluetoothAddress);
	}
	if (ssValue.str().empty() == false)
		ssValue << " ";
	ssValue << "(Ruuvi)";
	return(ssValue.str());
}
std::string Ruuvi_Temp::WriteCache(void) const
{
	std::ostringstream ssValue;
	ssValue << Time;
	ssValue << "\t" << Temperature;
	ssValue << "\t" << TemperatureMin;
	ssValue << "\t" << TemperatureMax;
	ssValue << "\t" << Humidity;
	ssValue << "\t" << HumidityMin;
	ssValue << "\t" << HumidityMax;
	ssValue << "\t" << Pressure;
	ssValue << "\t" << PressureMin;
	ssValue << "\t" << PressureMax;
	ssValue << "\t" << AccelerationX;
	ssValue << "\t" << AccelerationY;
	ssValue << "\t" << AccelerationZ;
	ssValue << "\t" << Battery;
	ssValue << "\t" << TXPower;
	ssValue << "\t" << int(MovementCounter);
	ssValue << "\t" << MeasurementSequenceNumber;
	ssValue << "\t" << Averages;
	ssValue << "\t" << ba2string(BluetoothAddress);
	ssValue << "\t" << ThermometerType2String(Model);
	return(ssValue.str());
}
bool Ruuvi_Temp::ReadCache(const std::string& data)
{
	bool rval = false;
	std::istringstream ssValue(data);
	ssValue >> Time;
	ssValue >> Temperature;
	ssValue >> TemperatureMin;
	ssValue >> TemperatureMax;
	ssValue >> Humidity;
	ssValue >> HumidityMin;
	ssValue >> HumidityMax;
	ssValue >> Pressure;
	ssValue >> PressureMin;
	ssValue >> PressureMax;
	ssValue >> AccelerationX;
	ssValue >> AccelerationY;
	ssValue >> AccelerationZ;
	ssValue >> Battery;
	ssValue >> TXPower;
	ssValue >> MovementCounter;
	ssValue >> MeasurementSequenceNumber;
	ssValue >> Averages;
	std::string TempString;
	ssValue >> TempString;
	BluetoothAddress = string2ba(TempString);
	ssValue >> TempString;
	Model = String2ThermometerType(TempString);
	return(rval);
}
bool Ruuvi_Temp::ReadMSG(const uint16_t Manufacturer, const std::vector<uint8_t>& Data)  // Decode data from Manufacturer specific data from a Ruuvi sensor. This is the data that is broadcast in the advertisement packets, and can be received without connecting to the sensor.
{
	if ((Manufacturer == 0x0499) && (Data[0] == 5)) // Ruuvi Data format 5 (RAWv2)
	{
		// [2026-04-15T09:36:03] 46 [DD:4C:E8:7A:11:6E] (Flags) 06 (Manu) 0499:050A514E65C7C10378FE3CFFCCB9760EE1CADD4CE87A116E
		Temperature = short(Data[1]) << 8 | short(Data[2]);
		Humidity = int(Data[3]) << 8 | int(Data[4]);
		Pressure = int(Data[5]) << 8 | int(Data[6]);
		AccelerationX = short(Data[7]) << 8 | short(Data[8]);
		AccelerationY = short(Data[9]) << 8 | short(Data[10]);
		AccelerationZ = short(Data[11]) << 8 | short(Data[12]);
		Battery = (int(Data[13]) << 8 | int(Data[14])) >> 5; // Power info (11+5bit unsigned), first 11 bits is the battery voltage above 1.6V, in millivolts (1.6V to 3.646V range).
		TXPower = (int(Data[13]) << 8 | int(Data[14])) & 0x1F; // Last 5 bits unsigned are the TX power above -40dBm, in 2dBm steps. (-40dBm to +20dBm range)
		MovementCounter = Data[15];
		MeasurementSequenceNumber = int(Data[16]) << 8 | int(Data[17]);
		BluetoothAddress = { Data[23], Data[22], Data[21], Data[20], Data[19], Data[18] };
		Model = ThermometerType::RUUVI;
		Averages = 1;
		time(&Time);
	}
	return(IsValid());
}
void Ruuvi_Temp::SetMinMax(const Ruuvi_Temp& a)
{
	TemperatureMin = TemperatureMin < Temperature ? TemperatureMin : Temperature;
	TemperatureMax = TemperatureMax > Temperature ? TemperatureMax : Temperature;
	TemperatureMin = TemperatureMin < a.TemperatureMin ? TemperatureMin : a.TemperatureMin;
	TemperatureMax = TemperatureMax > a.TemperatureMax ? TemperatureMax : a.TemperatureMax;
	HumidityMin = HumidityMin < Humidity ? HumidityMin : Humidity;
	HumidityMax = HumidityMax > Humidity ? HumidityMax : Humidity;
	HumidityMin = HumidityMin < a.HumidityMin ? HumidityMin : a.HumidityMin;
	HumidityMax = HumidityMax > a.HumidityMax ? HumidityMax : a.HumidityMax;
	PressureMin = PressureMin < Pressure ? PressureMin : Pressure;
	PressureMax = PressureMax > Pressure ? PressureMax : Pressure;
	PressureMin = PressureMin < a.PressureMin ? PressureMin : a.PressureMin;
	PressureMax = PressureMax > a.PressureMax ? PressureMax : a.PressureMax;
}
void Ruuvi_Temp::NormalizeTime(granularity type)
{
	if (type == day)
		Time = (Time / DAY_SAMPLE) * DAY_SAMPLE;
	else if (type == week)
		Time = (Time / WEEK_SAMPLE) * WEEK_SAMPLE;
	else if (type == month)
		Time = (Time / MONTH_SAMPLE) * MONTH_SAMPLE;
	else if (type == year)
	{
		struct tm UTC;
		if (0 != localtime_r(&Time, &UTC))
		{
			UTC.tm_hour = 0;
			UTC.tm_min = 0;
			UTC.tm_sec = 0;
			Time = mktime(&UTC);
		}
	}
	else if (type == minute)
	{
		struct tm UTC;
		if (0 != localtime_r(&Time, &UTC))
		{
			UTC.tm_sec = 0;
			Time = mktime(&UTC);
		}
	}
}
Ruuvi_Temp::granularity Ruuvi_Temp::GetTimeGranularity(void) const
{
	granularity rval = granularity::day;
	struct tm UTC;
	if (0 != localtime_r(&Time, &UTC))
	{
		//if (((UTC.tm_hour == 0) && (UTC.tm_min == 0)) || ((UTC.tm_hour == 23) && (UTC.tm_min == 0) && (UTC.tm_isdst == 1)))
		if ((UTC.tm_hour == 0) && (UTC.tm_min == 0))
			rval = granularity::year;
		else if ((UTC.tm_hour % 2 == 0) && (UTC.tm_min == 0))
			rval = granularity::month;
		else if ((UTC.tm_min == 0) || (UTC.tm_min == 30))
			rval = granularity::week;
	}
	return(rval);
}
Ruuvi_Temp& Ruuvi_Temp::operator +=(const Ruuvi_Temp& b)
{
	if (!IsValid() && b.IsValid())	// If "this" is not valid but "b" is valid, then copy "b" to "this". This allows the use of the += operator to initialize an object with the first value, and then average in subsequent values.
	{
		*this = b;
	}	
	else if (b.IsValid())
	{
		const Ruuvi_Temp InvalidRuuvi;	// Create an invalid Ruuvi_Temp object to use for comparison
		Time = std::max(Time, b.Time); // Use the maximum time (newest time)
		if (Temperature == InvalidRuuvi.Temperature)
			Temperature = b.Temperature;
		else if (b.Temperature != InvalidRuuvi.Temperature)
			Temperature = ((Temperature * Averages) + (b.Temperature * b.Averages)) / (Averages + b.Averages);
		TemperatureMin = std::min(std::min(Temperature, TemperatureMin), b.TemperatureMin);
		TemperatureMax = std::max(std::max(Temperature, TemperatureMax), b.TemperatureMax);
		if (Humidity == InvalidRuuvi.Humidity)
			Humidity = b.Humidity;
		else if (b.Humidity != InvalidRuuvi.Humidity)
			Humidity = ((Humidity * Averages) + (b.Humidity * b.Averages)) / (Averages + b.Averages);
		HumidityMin = std::min(std::min(Humidity, HumidityMin), b.HumidityMin);
		HumidityMax = std::max(std::max(Humidity, HumidityMax), b.HumidityMax);
		if (Pressure == InvalidRuuvi.Pressure)
			Pressure = b.Pressure;
		else if (b.Pressure != InvalidRuuvi.Pressure)
			Pressure = ((Pressure * Averages) + (b.Pressure * b.Averages)) / (Averages + b.Averages);
		PressureMin = std::min(std::min(Pressure, PressureMin), b.PressureMin);
		PressureMax = std::max(std::max(Pressure, PressureMax), b.PressureMax);
		if (AccelerationX == InvalidRuuvi.AccelerationX)
			AccelerationX = b.AccelerationX;
		else if (b.AccelerationX != InvalidRuuvi.AccelerationX)
			AccelerationX = ((AccelerationX * Averages) + (b.AccelerationX * b.Averages)) / (Averages + b.Averages);
		if (AccelerationY == InvalidRuuvi.AccelerationY)
			AccelerationY = b.AccelerationY;
		else if (b.AccelerationY != InvalidRuuvi.AccelerationY)
			AccelerationY = ((AccelerationY * Averages) + (b.AccelerationY * b.Averages)) / (Averages + b.Averages);
		if (AccelerationZ == InvalidRuuvi.AccelerationZ)
			AccelerationZ = b.AccelerationZ;
		else if (b.AccelerationZ != InvalidRuuvi.AccelerationZ)
			AccelerationZ = ((AccelerationZ * Averages) + (b.AccelerationZ * b.Averages)) / (Averages + b.Averages);
		if (Battery == InvalidRuuvi.Battery)
			Battery = b.Battery;
		else if (b.Battery != InvalidRuuvi.Battery)
			Battery = std::min(Battery, b.Battery);
		if (TXPower == InvalidRuuvi.TXPower)
			TXPower = b.TXPower;
		else if (b.TXPower != InvalidRuuvi.TXPower)
			TXPower = std::min(TXPower, b.TXPower);
		if (MovementCounter == InvalidRuuvi.MovementCounter)
			MovementCounter = b.MovementCounter;
		else if (b.MovementCounter != InvalidRuuvi.MovementCounter)
			MovementCounter = std::max(MovementCounter, b.MovementCounter);
		if (MeasurementSequenceNumber == InvalidRuuvi.MeasurementSequenceNumber)
			MeasurementSequenceNumber = b.MeasurementSequenceNumber;
		else if (b.MeasurementSequenceNumber != InvalidRuuvi.MeasurementSequenceNumber)
			MeasurementSequenceNumber = std::max(MeasurementSequenceNumber, b.MeasurementSequenceNumber);
		if (BluetoothAddress == bdaddr_t{}) // This is important in case "a" was initialized but not valid
			BluetoothAddress = b.BluetoothAddress;
		Averages += b.Averages; // existing average + new average
	}
	return(*this);
}
class Ruuvi_Device : public Ruuvi_Temp {
public:
	enum class ConnectionState {
		Disconnected,
		StartConnect, Connecting,
		//Connected,
		StartNotify, Notifying,
		//Notified,
		StartDownloading, Downloading,
		Disconnect
	};
	Ruuvi_Device() :
		State(ConnectionState::Disconnected),
		Connectable(false),
		MACAddress({ 0 }),
		SerialNumber(0),
		LastDownload(0),
		bdaddr_type(LE_PUBLIC_ADDRESS)
	{};
	ConnectionState GetState(void) const { return(State); }
	ConnectionState NextState(void);
	ConnectionState SetState(ConnectionState value) { auto oldState = State; State = value; return(oldState); }
	ConnectionState ResetState(void) { auto oldState = State; State = ConnectionState::Disconnected; return(oldState); }
	bool GetConnectable(void) const { return(Connectable); }
	bool SetConnectable(bool value) { auto oldValue = Connectable; Connectable = value; return(oldValue); }
	time_t GetLastDownload(void) const { return(LastDownload); }
	time_t SetLastDownload(time_t value) { auto oldValue = LastDownload; LastDownload = value; return(oldValue); }
	std::string GetFirmwareVersion(void) const { return(FirmwareVersion); }
	std::string SetFirmwareVersion(const std::string& value) { auto oldValue = FirmwareVersion; FirmwareVersion = value; return(oldValue); }
	std::string GetHardwareVersion(void) const { return(HardwareVersion); }
	std::string SetHardwareVersion(const std::string& value) { auto oldValue = HardwareVersion; HardwareVersion = value; return(oldValue); }
	bdaddr_t GetMACAddress(void) const { return(BluetoothAddress); }
	bdaddr_t SetMACAddress(const bdaddr_t& value) { auto oldValue = BluetoothAddress; BluetoothAddress = value; return(oldValue); }
	unsigned short GetSerialNumber(void) const { return(SerialNumber); }
	unsigned short SetSerialNumber(unsigned short value) { auto oldValue = SerialNumber; SerialNumber = value; return(oldValue); }
	const Ruuvi_Temp GetLastReading(void) const { return(*this); }
	Ruuvi_Device& SetLastReading(const Ruuvi_Temp& b) { Ruuvi_Temp::operator=(b); return *this; }
	std::map<std::string, std::string> bluez_Characteristics;
	uint8_t GetBDAddrType(void) const { return(bdaddr_type); }
	uint8_t SetBDAddrType(uint8_t value) { auto oldValue = bdaddr_type; bdaddr_type = value; return(oldValue); }
private:
	ConnectionState State;
	bool Connectable;
	std::string FirmwareVersion;
	std::string HardwareVersion;
	bdaddr_t MACAddress;
	unsigned short SerialNumber;
	time_t LastDownload;
	uint8_t bdaddr_type;
};
Ruuvi_Device::ConnectionState Ruuvi_Device::NextState(void)
{
	ConnectionState oldState = State;
	switch (State)
	{
	case ConnectionState::Disconnected:
		State = ConnectionState::StartConnect;
		break;
	case ConnectionState::StartConnect:
		State = ConnectionState::Connecting;
		break;
	case ConnectionState::Connecting:
		State = ConnectionState::StartNotify;
		break;
	case ConnectionState::StartNotify:
		State = ConnectionState::Notifying;
		break;
	case ConnectionState::Notifying:
		State = ConnectionState::StartDownloading;
		break;
	case ConnectionState::StartDownloading:
		State = ConnectionState::Downloading;
		break;
	case ConnectionState::Downloading:
		State = ConnectionState::Disconnect;
		break;
	default:
		State = ConnectionState::Disconnected;
		break;
	}
	return(oldState);
}
/////////////////////////////////////////////////////////////////////////////
std::string Nordic2Console(const uint8_t Data[11])
{
	std::ostringstream ssValue;
	for (auto index = 0; index < 3; index++)
		switch (Data[index])
		{
		case 0x05:
			ssValue << " (heartbeat)";
			index+=3;
			break;
		case 0x30:
			ssValue << " (temp)";
			break;
		case 0x31:
			ssValue << " (humi)";
			break;
		case 0x32:
			ssValue << " (pres)";
			break;
		case 0x3A:
			ssValue << " (all)";
			break;
		case 0x10:
			ssValue << " (RX)";
			break;
		case 0x11:
			ssValue << " (TX)";
			break;
		default:
			ssValue << " (Unknown)";
		}
	if (Data[2] == 0x11)
	{
		ssValue << " " << timeToISO8601(time_t((Data[7] << 24U) | (Data[8] << 16U) | (Data[9] << 8U) | (Data[10])));
		ssValue << " " << timeToISO8601(time_t((Data[3] << 24U) | (Data[4] << 16U) | (Data[5] << 8U) | (Data[6])));
	}
	else if (Data[3] == 0xFF &&
		Data[4] == 0xFF &&
		Data[5] == 0xFF &&
		Data[6] == 0xFF &&
		Data[7] == 0xFF &&
		Data[8] == 0xFF &&
		Data[9] == 0xFF &&
		Data[10] == 0xFF)
	{ 
		ssValue << " (No more logs)";
	}
	return(ssValue.str());	
}
/////////////////////////////////////////////////////////////////////////////
std::map<bdaddr_t, ThermometerType> AllThermometers;
std::map<bdaddr_t, std::queue<Govee_Temp>> GoveeTemperatures;
std::map<bdaddr_t, std::queue<Ruuvi_Temp>> RuuviTemperatures;
std::map<bdaddr_t, Govee_Device> GoveeDevices;
std::map<bdaddr_t, Ruuvi_Device> RuuviDevices;
/////////////////////////////////////////////////////////////////////////////
volatile bool bRun = true; // This is declared volatile so that the compiler won't optimized it out of loops later in the code
void SignalHandlerSIGINT(int signal)
{
	bRun = false;
	std::cerr << ConsoleYellow << "***************** SIGINT: Caught Ctrl-C, finishing loop and quitting. *****************" << ConsoleReset << std::endl;
}
void SignalHandlerSIGHUP(int signal)
{
	bRun = false;
	std::cerr << ConsoleYellow << "***************** SIGHUP: Caught HangUp, finishing loop and quitting. *****************" << ConsoleReset << std::endl;
}
void SignalHandlerSIGALRM(int signal)
{
	if (ConsoleVerbosity > 0)
		std::cout << ConsoleYellow << "[" << getTimeISO8601(true) << "] ***************** SIGALRM: Caught Alarm. *****************" << ConsoleReset << std::endl;
}
/////////////////////////////////////////////////////////////////////////////
bool ValidateDirectory(const std::filesystem::path& DirectoryName, const bool bWriteable = true)
{
	bool rval = false;
	// https://linux.die.net/man/2/stat
	struct stat64 StatBuffer;
	if (0 == stat64(DirectoryName.c_str(), &StatBuffer))
		if (S_ISDIR(StatBuffer.st_mode))
		{
			// https://linux.die.net/man/2/access
			int mode = R_OK;
			if (bWriteable)
				mode |= W_OK;
			// Check if the directory is readable and writeable
			if (0 == access(DirectoryName.c_str(), mode))
				rval = true;
			else
			{
				switch (errno)
				{
				case EACCES:
					std::cerr << DirectoryName << " (" << errno << ") The requested access would be denied to the file, or search permission is denied for one of the directories in the path prefix of pathname." << std::endl;
					break;
				case ELOOP:
					std::cerr << DirectoryName << " (" << errno << ") Too many symbolic links were encountered in resolving pathname." << std::endl;
					break;
				case ENAMETOOLONG:
					std::cerr << DirectoryName << " (" << errno << ") pathname is too long." << std::endl;
					break;
				case ENOENT:
					std::cerr << DirectoryName << " (" << errno << ") A component of pathname does not exist or is a dangling symbolic link." << std::endl;
					break;
				case ENOTDIR:
					std::cerr << DirectoryName << " (" << errno << ") A component used as a directory in pathname is not, in fact, a directory." << std::endl;
					break;
				case EROFS:
					std::cerr << DirectoryName << " (" << errno << ") Write permission was requested for a file on a read-only file system." << std::endl;
					break;
				case EFAULT:
					std::cerr << DirectoryName << " (" << errno << ") pathname points outside your accessible address space." << std::endl;
					break;
				case EINVAL:
					std::cerr << DirectoryName << " (" << errno << ") mode was incorrectly specified." << std::endl;
					break;
				case EIO:
					std::cerr << DirectoryName << " (" << errno << ") An I/O error occurred." << std::endl;
					break;
				case ENOMEM:
					std::cerr << DirectoryName << " (" << errno << ") Insufficient kernel memory was available." << std::endl;
					break;
				case ETXTBSY:
					std::cerr << DirectoryName << " (" << errno << ") Write access was requested to an executable which is being executed." << std::endl;
					break;
				default:
					std::cerr << DirectoryName << " (" << errno << ") An unknown error." << std::endl;
				}
			}
		}
	return(rval);
}
// Create a standardized logfile name for this program based on a Bluetooth address and the global parameter of the log file directory.
std::filesystem::path GenerateLogFileName(const bdaddr_t &a, const ThermometerType TheThermometerType = ThermometerType::Unknown, time_t timer = 0)
{
	std::ostringstream OutputFilename;
	// Original version of filename was formatted gvh507x_XXXX with only last two bytes of bluetooth address
	// Second version of filename was formatted gvh507x_XXXXXXXXXXXX with all six bytes of the bluetooth address
	// Third version of filename is formatted gvh-XXXXXXXXXXXX because I've been tired of the 507x for the past two years (2023-04-03)
	//OutputFilename << "gvh507x_";
	//OutputFilename << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(a.b[1]);
	//OutputFilename << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(a.b[0]);
	// The New Format Log File Name includes the entire Bluetooth Address, making it much easier to recognize and add to MRTG config files.
	if (TheThermometerType == ThermometerType::RUUVI)
		OutputFilename << "ruuvi-";
	else
		OutputFilename << "gvh-";
	std::string btAddress(ba2string(a));
	for (auto pos = btAddress.find(':'); pos != std::string::npos; pos = btAddress.find(':'))
		btAddress.erase(pos, 1);
	OutputFilename << btAddress;
	if (timer == 0)
		time(&timer);
	struct tm UTC;
	if (0 != gmtime_r(&timer, &UTC))
		if (!((UTC.tm_year == 70) && (UTC.tm_mon == 0) && (UTC.tm_mday == 1)))
			OutputFilename << "-" << std::dec << UTC.tm_year + 1900 << "-" << std::setw(2) << std::setfill('0') << UTC.tm_mon + 1;
	OutputFilename << ".txt";
	std::filesystem::path NewFormatFileName(LogDirectory / OutputFilename.str());
	return(NewFormatFileName);
}
void GeneratePersistenceFile(std::map<bdaddr_t, ThermometerType> & ThermometerTypes, std::map<bdaddr_t, Govee_Device> & GoveeDevices, std::map<bdaddr_t, Ruuvi_Device> & RuuviDevices, const std::filesystem::path& PersistenceFileName = "gvh-thermometer-types.txt")
{
	if (!ThermometerTypes.empty())
	{
		if (ConsoleVerbosity > 1)
			for (auto const& [TheAddress, TheType] : ThermometerTypes)
			{
				std::cout << "[-------------------] [" << ba2string(TheAddress) << "] " << ThermometerType2String(TheType);
				if (auto search = GoveeDevices.find(TheAddress); search != GoveeDevices.end())
				{
					std::cout << " " << timeToISO8601(search->second.GetLastDownload());
					if (!search->second.GetHardwareVersion().empty())
						std::cout << " HW:" << search->second.GetHardwareVersion();
					if (!search->second.GetFirmwareVersion().empty())
						std::cout << " FW:" << search->second.GetFirmwareVersion();
					if (search->second.GetSerialNumber() != 0)
						std::cout << " SN:" << std::dec << search->second.GetSerialNumber();
				}
				else if (auto search = RuuviDevices.find(TheAddress); search != RuuviDevices.end())
				{
					std::cout << " " << timeToISO8601(search->second.GetLastDownload());
					if (!search->second.GetHardwareVersion().empty())
						std::cout << " HW:" << search->second.GetHardwareVersion();
					if (!search->second.GetFirmwareVersion().empty())
						std::cout << " FW:" << search->second.GetFirmwareVersion();
					if (search->second.GetSerialNumber() != 0)
						std::cout << " SN:" << std::dec << search->second.GetSerialNumber();
				}
				std::cout << std::endl;
			}
		// If PersistenceData has updated information, write new data to file
		std::filesystem::path filename(LogDirectory / PersistenceFileName);
		time_t MostRecentDownload(0);
		for (auto const& [TheAddress, TheDevice] : GoveeDevices)
			if (MostRecentDownload < TheDevice.GetLastDownload())
				MostRecentDownload = TheDevice.GetLastDownload();
		for (auto const& [TheAddress, TheDevice] : RuuviDevices)
			if (MostRecentDownload < TheDevice.GetLastDownload())
				MostRecentDownload = TheDevice.GetLastDownload();
#ifdef LIMIT_WRITES_TO_PERSISTENCE_DATA_FILE
		bool NewData(true);
		struct stat64 StatBuffer({ 0 });
		StatBuffer.st_mtim.tv_sec = 0;
		if (0 == stat64(filename.c_str(), &StatBuffer))
		{
			// compare the date of the file with the most recent data in the structure.
			if (MostRecentDownload <= StatBuffer.st_mtim.tv_sec)
				NewData = false;
		}
		if (NewData)
#endif // LIMIT_WRITES_TO_PERSISTENCE_DATA_FILE
		{
			std::ofstream PersistenceFile(filename, std::ios_base::out | std::ios_base::trunc);
			if (PersistenceFile.is_open())
			{
				for (auto const& [TheAddress, TheType] : ThermometerTypes)
				{
					PersistenceFile << ba2string(TheAddress) << "\t" << ThermometerType2String(TheType);
					if (auto search = GoveeDevices.find(TheAddress); search != GoveeDevices.end())
					{
						if (0 != search->second.GetLastDownload())
							PersistenceFile << "\t" << timeToISO8601(search->second.GetLastDownload());
						if (!search->second.GetHardwareVersion().empty())
							PersistenceFile << "\tHW:" << search->second.GetHardwareVersion();
						if (!search->second.GetFirmwareVersion().empty())
							PersistenceFile << "\tFW:" << search->second.GetFirmwareVersion();
						if (search->second.GetSerialNumber() != 0)
							PersistenceFile << "\tSN:" << std::dec << search->second.GetSerialNumber();
					}
					else if (auto search = RuuviDevices.find(TheAddress); search != RuuviDevices.end())
					{
						if (0 != search->second.GetLastDownload())
							PersistenceFile << "\t" << timeToISO8601(search->second.GetLastDownload());
						if (!search->second.GetHardwareVersion().empty())
							PersistenceFile << "\tHW:" << search->second.GetHardwareVersion();
						if (!search->second.GetFirmwareVersion().empty())
							PersistenceFile << "\tFW:" << search->second.GetFirmwareVersion();
						if (search->second.GetSerialNumber() != 0)
							PersistenceFile << "\tSN:" << std::dec << search->second.GetSerialNumber();
					}
					PersistenceFile << std::endl;
				}
				PersistenceFile.close();
				struct utimbuf Persistut({ 0 });
				Persistut.actime = MostRecentDownload;
				Persistut.modtime = MostRecentDownload;
				utime(filename.c_str(), &Persistut);
				if (ConsoleVerbosity > 1)
					std::cout << "[" << getTimeISO8601(true) << "] Writing: " << filename.native() << std::endl;
			}
		}
	}
}
void ReadPersistenceFile(std::map<bdaddr_t, ThermometerType>& ThermometerTypes, std::map<bdaddr_t, Govee_Device>& GoveeDevices, std::map<bdaddr_t, Ruuvi_Device>& RuuviDevices, const std::filesystem::path& PersistenceFileName = "gvh-thermometer-types.txt")
{
	if (!CacheDirectory.empty()) // 2025-04-22 This is deprecated, but kept around to import an old file first if upgrading. 
	{
		std::filesystem::path CacheTypesFileName(CacheDirectory / "gvh-types-cache.txt"); // 2024-09-25 This location was a bad choice and has been deprecated to the logfile location (gvh-thermometer-types.txt)
		std::ifstream TheFile(CacheTypesFileName);
		if (TheFile.is_open())
		{
			if (ConsoleVerbosity > 0)
				std::cout << "[" << getTimeISO8601(true) << "] Reading: " << CacheTypesFileName.string() << std::endl;
			else
				std::cerr << "Reading: " << CacheTypesFileName.string() << std::endl;
			std::string TheLine;
			while (std::getline(TheFile, TheLine))
			{
				std::smatch BluetoothAddress;
				if (std::regex_search(TheLine, BluetoothAddress, BluetoothAddressRegex))
				{
					bdaddr_t TheBlueToothAddress(string2ba(BluetoothAddress.str()));
					const std::string delimiters(" \t");
					auto i = TheLine.find_first_of(delimiters);		// Find first delimiter
					i = TheLine.find_first_not_of(delimiters, i);	// Move past consecutive delimiters
					std::string theType = (i == std::string::npos) ? "" : TheLine.substr(i);
					ThermometerTypes.insert_or_assign(TheBlueToothAddress, String2ThermometerType(theType));
				}
			}
			TheFile.close();
		}
	}
	if (!LogDirectory.empty()) // 2025-04-22 We always want to read the list of thermometer types at startup. It's low impact.
	{
		// 2025-04-22 I'm deprecating the seperate file gvh-lastdownload.txt so reading it before I read gvh-thermometer-types.txt
		///////////////////////////////////////////////////////////////////////////////////////////////
		// Read Persistence Data about when the last connection and download of data was done as opposed to listening for advertisments
		// We don't want to connect too often because it uses more battery on the device, but it's nice to have a more consistent 
		// timeline of data occasionally.
		std::filesystem::path filename(LogDirectory / "gvh-lastdownload.txt");
		std::ifstream TheFile(filename);
		if (TheFile.is_open())
		{
			if (ConsoleVerbosity > 0)
				std::cout << "[" << getTimeISO8601(true) << "] Reading: " << filename.string() << std::endl;
			else
				std::cerr << "Reading: " << filename.string() << std::endl;
			std::string TheLine;
			while (std::getline(TheFile, TheLine))
			{
				// rudimentary line checking. It has a BT Address and has a Tab character
				std::smatch BluetoothAddress;
				if (std::regex_search(TheLine, BluetoothAddress, BluetoothAddressRegex))
				{
					bdaddr_t TheBlueToothAddress(string2ba(BluetoothAddress.str()));
					const std::string delimiters(" \t");
					auto i = TheLine.find_first_of(delimiters);		// Find first delimiter
					i = TheLine.find_first_not_of(delimiters, i);	// Move past consecutive delimiters
					if (i != std::string::npos)
					{
						auto CurrentDeviceInfo = GoveeDevices.find(TheBlueToothAddress);
						if (CurrentDeviceInfo == GoveeDevices.end())
						{
							Govee_Device newdevice;
							newdevice.SetMACAddress(TheBlueToothAddress);
							GoveeDevices.insert(std::make_pair(TheBlueToothAddress, newdevice));
							CurrentDeviceInfo = GoveeDevices.find(TheBlueToothAddress);
						}
						CurrentDeviceInfo->second.SetLastDownload(ISO8601totime(TheLine.substr(i)));
					}
				}
			}
			TheFile.close();
		}
		std::filesystem::path CacheTypesFileName(LogDirectory / PersistenceFileName);
		TheFile.open(CacheTypesFileName);
		if (TheFile.is_open())
		{
			if (ConsoleVerbosity > 0)
				std::cout << "[" << getTimeISO8601(true) << "] Reading: " << CacheTypesFileName.string() << std::endl;
			else
				std::cerr << "Reading: " << CacheTypesFileName.string() << std::endl;
			//const std::regex PersistenceRegex("(^(((([[:xdigit:]]{2}:){5}))[[:xdigit:]]{2})\t([^\t]+)\t([^\t]+)\tHW:([^\t]+)\tFW:([^\t]+)\tSN:([^\t]+)$)");
			std::string TheLine;
			while (std::getline(TheFile, TheLine))
			{
				std::smatch BluetoothAddress;
				if (std::regex_search(TheLine, BluetoothAddress, BluetoothAddressRegex))
				{
					bdaddr_t TheBlueToothAddress(string2ba(BluetoothAddress.str()));

					std::stringstream ssLine(TheLine);
					std::string Element;
					std::vector<std::string> TheLineElements;
					while (std::getline(ssLine, Element, '\t'))
						TheLineElements.push_back(Element);
					
					if (TheLineElements.size() > 1)
					{
						ThermometerTypes[TheBlueToothAddress] = String2ThermometerType(TheLineElements[1]);
						if (TheLineElements.size() > 2)
						{
							if (ThermometerTypes[TheBlueToothAddress] == ThermometerType::RUUVI)
							{
								RuuviDevices[TheBlueToothAddress].SetMACAddress(TheBlueToothAddress);
								RuuviDevices[TheBlueToothAddress].SetModel(ThermometerTypes[TheBlueToothAddress]);
								RuuviDevices[TheBlueToothAddress].SetLastDownload(ISO8601totime(TheLineElements[2]));
							}
							else
							{
								GoveeDevices[TheBlueToothAddress].SetMACAddress(TheBlueToothAddress);
								GoveeDevices[TheBlueToothAddress].SetModel(ThermometerTypes[TheBlueToothAddress]);
								GoveeDevices[TheBlueToothAddress].SetLastDownload(ISO8601totime(TheLineElements[2]));
								if (TheLineElements.size() > 3)
									if (TheLineElements[3].substr(0, 3) == "HW:")
									{
										TheLineElements[3].erase(0, 3);
										GoveeDevices[TheBlueToothAddress].SetHardwareVersion(TheLineElements[3]);
									}
								if (TheLineElements.size() > 4)
									if (TheLineElements[4].substr(0, 3) == "FW:")
									{
										TheLineElements[4].erase(0, 3);
										GoveeDevices[TheBlueToothAddress].SetFirmwareVersion(TheLineElements[4]);
									}
								if (TheLineElements.size() > 5)
									if (TheLineElements[5].substr(0, 3) == "SN:")
									{
										TheLineElements[5].erase(0, 3);
										GoveeDevices[TheBlueToothAddress].SetSerialNumber(std::stoi(TheLineElements[5]));
									}
							}
						}
					}
				}
			}
			TheFile.close();
		}
	}
}
template <typename T> bool GenerateLogFile(std::map<bdaddr_t, std::queue<T>> &AddressTemperatureMap)
{
	bool rval = false;
	if (!LogDirectory.empty())
	{
		if (ConsoleVerbosity > 1)
			std::cout << "[" << getTimeISO8601(true) << "] GenerateLogFile: " << LogDirectory.native() << std::endl;
		for (auto& [TheAddress, LogData] : AddressTemperatureMap)
		{
			if (!LogData.empty()) // Only open the log file if there are entries to add
			{
				std::filesystem::path filename(GenerateLogFileName(TheAddress, LogData.front().GetModel()));
				std::ofstream LogFile(filename, std::ios_base::out | std::ios_base::app | std::ios_base::ate);
				if (LogFile.is_open())
				{
					time_t MostRecentData(0);
					while (!LogData.empty())
					{
						LogFile << LogData.front().WriteTXT() << std::endl;
						MostRecentData = std::max(LogData.front().Time, MostRecentData);
						LogData.pop();
					}
					LogFile.close();
					struct utimbuf Log_ut({ 0 });
					Log_ut.actime = MostRecentData;
					Log_ut.modtime = MostRecentData;
					utime(filename.c_str(), &Log_ut);
					rval = true;
					if (ConsoleVerbosity > 1)
						std::cout << "[" << getTimeISO8601(true) << "] Writing: " << filename.native() << std::endl;
				}
			}
		}
	}
	else
	{
		// clear the queued data if LogDirectory not specified
		for (auto& [TheAddress, LogData] : AddressTemperatureMap)
			while (!LogData.empty())
				LogData.pop();
	}
	return(rval);
}
bool GetLogEntry(const bdaddr_t &InAddress, const int Minutes, Govee_Temp & OutValue)
{
	// Returned value is now the average of whatever values were recorded over the previous 5 minutes
	bool rval = false;
	std::ifstream TheFile(GenerateLogFileName(InAddress));
	if (TheFile.is_open())
	{
		time_t now = ISO8601totime(getTimeISO8601());
		std::queue<Govee_Temp> LogValues;

		TheFile.seekg(0, std::ios_base::end);      //Start at end of file
		do
		{
			char ch = ' ';                             //Init ch not equal to '\n'
			while (ch != '\n')
			{
				TheFile.seekg(-2, std::ios_base::cur); //Two steps back, this means we will NOT check the last character
				if ((int)TheFile.tellg() <= 0)         //If passed the start of the file,
				{
					TheFile.seekg(0);                  //this is the start of the line
					break;
				}
				TheFile.get(ch);                       //Check the next character
			}
			auto FileStreamPos = TheFile.tellg(); // Save Current Stream Position
			std::string TheLine;
			std::getline(TheFile, TheLine);
			TheFile.seekg(FileStreamPos);	// Move Stream position to where it was before reading TheLine

			char buffer[256];
			if (TheLine.size() < sizeof(buffer))
			{
				TheLine.copy(buffer, TheLine.size());
				buffer[TheLine.size()] = '\0';
				std::string theDate(strtok(buffer, "\t"));
				std::string theTemp(strtok(NULL, "\t"));
				std::string theHumidity(strtok(NULL, "\t"));
				std::string theBattery(strtok(NULL, "\t"));
				Govee_Temp TheValue(ISO8601totime(theDate), atof(theTemp.c_str()), atof(theHumidity.c_str()), atoi(theBattery.c_str()));
				if ((Minutes == 0) && LogValues.empty()) // HACK: Special Case to always accept the last logged value
					LogValues.push(TheValue);
				if ((Minutes * 60.0) < difftime(now, TheValue.Time))	// If this entry is more than Minutes parameter from current time, it's time to stop reading log file.
					break;
				LogValues.push(TheValue);
			}
		} while (TheFile.tellg() > 0);	// If we are at the beginning of the file, there's nothing more to do
		TheFile.close();
		if (!LogValues.empty())
			OutValue = Govee_Temp();
		while (!LogValues.empty())
		{
			OutValue += LogValues.front();
			LogValues.pop();
			rval = true;	// I'm doing this multiple times, but it was easier than having an extra check
		}
	}
	return(rval);
}
void GetMRTGOutput(const std::string& TheBlueToothAddressString, const int Minutes)
{
	bdaddr_t TheAddress = { string2ba(TheBlueToothAddressString) };
	Govee_Temp TheValue;
	if (GetLogEntry(TheAddress, Minutes, TheValue))
	{
		std::cout << std::dec; // make sure I'm putting things in decimal format
		std::cout << TheValue.GetHumidity() * 1000.0 << std::endl; // current state of the second variable, normally 'outgoing bytes count'
		std::cout << ((TheValue.GetTemperature() * 9.0 / 5.0) + 32.0) * 1000.0 << std::endl; // current state of the first variable, normally 'incoming bytes count'
		std::cout << " " << std::endl; // string (in any human readable format), uptime of the target.
		std::cout << TheBlueToothAddressString << std::endl; // string, name of the target.
	}
}
/////////////////////////////////////////////////////////////////////////////
std::map<bdaddr_t, std::vector<Govee_Temp>> GoveeMRTGLogs; // memory map of BT addresses and vector structure similar to MRTG Log Files
std::map<bdaddr_t, std::string> AllBluetoothTitles;
std::map<bdaddr_t, std::vector<Ruuvi_Temp>> RuuviMRTGLogs; // memory map of BT addresses and vector structure similar to MRTG Log Files
/////////////////////////////////////////////////////////////////////////////
std::filesystem::path GenerateCacheFileName(const bdaddr_t& TheBlueToothAddress, const ThermometerType TheThermometerType = ThermometerType::Unknown)
{
	std::string btAddress(ba2string(TheBlueToothAddress));
	for (auto pos = btAddress.find(':'); pos != std::string::npos; pos = btAddress.find(':'))
		btAddress.erase(pos, 1);
	std::ostringstream OutputFilename;
	if (TheThermometerType == ThermometerType::RUUVI)
		OutputFilename << "ruuvi-";
	else
		OutputFilename << "gvh-";
	OutputFilename << btAddress;
	OutputFilename << "-cache.txt";
	std::filesystem::path CacheFileName(CacheDirectory / OutputFilename.str());
	return(CacheFileName);
}
template <typename T> bool GenerateCacheFile(const bdaddr_t& TheBlueToothAddress, const std::vector<T>& MRTGLog)
{
	bool rval(false);
	if (!MRTGLog.empty())
	{
		std::filesystem::path MRTGCacheFile(GenerateCacheFileName(TheBlueToothAddress, MRTGLog[0].GetModel()));
		struct stat64 Stat({ 0 });	// Zero the stat64 structure when it's allocated
		stat64(MRTGCacheFile.c_str(), &Stat);	// This shouldn't change Stat if the file doesn't exist.
		if (difftime(MRTGLog[0].Time, Stat.st_mtim.tv_sec) > 60 * 60) // If Cache File has data older than 60 minutes, write it
		{
			std::ofstream CacheFile(MRTGCacheFile, std::ios_base::out | std::ios_base::trunc);
			if (CacheFile.is_open())
			{
				if (ConsoleVerbosity > 0)
					std::cout << "[" << getTimeISO8601(true) << "] Writing: " << MRTGCacheFile.native() << std::endl;
				else
					std::cerr << "Writing: " << MRTGCacheFile.native() << std::endl;
				CacheFile << "Cache: " << ba2string(TheBlueToothAddress) << " " << ProgramVersionString << std::endl;
				for (auto & i : MRTGLog)
					CacheFile << i.WriteCache() << std::endl;
				CacheFile.close();
				struct utimbuf ut({ 0 });
				ut.actime = MRTGLog[0].Time;
				ut.modtime = MRTGLog[0].Time;
				utime(MRTGCacheFile.c_str(), &ut);
				rval = true;
			}
		}
	}
	return(rval);
}
template <typename T> void GenerateCacheFile(std::map<bdaddr_t, std::vector<T>> &AddressTemperatureMap)
{
	if (!CacheDirectory.empty())
	{
		if (ConsoleVerbosity > 1)
			std::cout << "[" << getTimeISO8601(true) << "] GenerateCacheFile: " << CacheDirectory.native() << std::endl;
		for (auto const& [TheBlueToothAddress, MRTGLog] : AddressTemperatureMap)
			GenerateCacheFile(TheBlueToothAddress, MRTGLog);
	}
}
void ReadCacheDirectory(void)
{
	const std::regex CacheFileRegex("^(gvh-|ruuvi-)[[:xdigit:]]{12}-cache.txt");
	if (!CacheDirectory.empty())
	{
		if (ConsoleVerbosity > 1)
			std::cout << "[" << getTimeISO8601(true) << "] ReadCacheDirectory: " << CacheDirectory << std::endl;
		std::deque<std::filesystem::path> files;
		for (auto const& dir_entry : std::filesystem::directory_iterator{ CacheDirectory })
			if (dir_entry.is_regular_file())
				if (std::regex_match(dir_entry.path().filename().string(), CacheFileRegex))
					files.push_back(dir_entry);
		if (!files.empty())
		{
			sort(files.begin(), files.end());
			while (!files.empty())
			{
				std::ifstream TheFile(*files.begin());
				if (TheFile.is_open())
				{
					if (ConsoleVerbosity > 0)
						std::cout << "[" << getTimeISO8601(true) << "] Reading: " << files.begin()->string() << std::endl;
					else
						std::cerr << "Reading: " << files.begin()->string() << std::endl;
					std::string TheLine;
					if (std::getline(TheFile, TheLine))
					{
						const std::regex CacheFirstLineRegex("^Cache: ((([[:xdigit:]]{2}:){5}))[[:xdigit:]]{2}.*");
						// every Cache File should have a start line with the name Cache, the Bluetooth Address, and the creator version. 
						// TODO: check to make sure the version is compatible
						if (std::regex_match(TheLine, CacheFirstLineRegex))
						{
							std::smatch BluetoothAddress;
							if (std::regex_search(TheLine, BluetoothAddress, BluetoothAddressRegex))
							{
								bdaddr_t TheBlueToothAddress(string2ba(BluetoothAddress.str()));
								const std::regex GoveeCacheFileRegex("^gvh-[[:xdigit:]]{12}-cache.txt");
								const std::regex RuuviCacheFileRegex("^ruuvi-[[:xdigit:]]{12}-cache.txt");
								if (std::regex_match(files.begin()->filename().string(), GoveeCacheFileRegex))
								{
									ThermometerType CacheThermometerType = ThermometerType::Unknown;
									auto foo = AllThermometers.find(TheBlueToothAddress);
									if (foo != AllThermometers.end())
										CacheThermometerType = foo->second;
									std::vector<Govee_Temp> FakeMRTGFile;
									FakeMRTGFile.reserve(2 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT + YEAR_COUNT); // this might speed things up slightly
									while (std::getline(TheFile, TheLine))
									{
										Govee_Temp TheValue;
										TheValue.ReadCache(TheLine);
										if (TheValue.GetModel() == ThermometerType::Unknown)
											TheValue.SetModel(CacheThermometerType);
										FakeMRTGFile.push_back(TheValue);
									}
									if (FakeMRTGFile.size() == (2 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT + YEAR_COUNT)) // simple check to see if we are the right size
										GoveeMRTGLogs.insert(std::pair<bdaddr_t, std::vector<Govee_Temp>>(TheBlueToothAddress, FakeMRTGFile));
								}
								else if (std::regex_match(files.begin()->filename().string(), RuuviCacheFileRegex))
								{
									std::vector<Ruuvi_Temp> FakeMRTGFile;
									FakeMRTGFile.reserve(2 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT + YEAR_COUNT); // this might speed things up slightly
									while (std::getline(TheFile, TheLine))
									{
										Ruuvi_Temp TheValue;
										TheValue.ReadCache(TheLine);
										FakeMRTGFile.push_back(TheValue);
									}
									if (FakeMRTGFile.size() == (2 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT + YEAR_COUNT)) // simple check to see if we are the right size
										RuuviMRTGLogs.insert(std::pair<bdaddr_t, std::vector<Ruuvi_Temp>>(TheBlueToothAddress, FakeMRTGFile));
								}
							}
						}
					}
					TheFile.close();
				}
				files.pop_front();
			}
		}
	}
}
/////////////////////////////////////////////////////////////////////////////
enum class GraphType { daily, weekly, monthly, yearly};
// Returns a curated vector of data points specific to the requested graph type read directly from a real MRTG log file on disk.
void ReadMRTGData(const std::filesystem::path& MRTGLogFileName, std::vector<Govee_Temp>& TheValues, const GraphType graph = GraphType::daily)
{
	std::ifstream TheInFile(MRTGLogFileName);
	if (TheInFile.is_open())
	{
		TheValues.clear();
		std::string Line;
		while (std::getline(TheInFile, Line))
		{
			std::stringstream Source(Line);
			time_t tim;
			double tem;
			double hum;
			Source >> tim;
			Source >> hum;
			Source >> tem;
			hum /= 1000.0;
			tem /= 1000.0;
			Govee_Temp TheValue(tim, tem, hum, 0);
			TheValues.push_back(TheValue);
		}
		TheInFile.close();
		if (graph == GraphType::daily)
		{
			TheValues.resize(603); // get rid of anything beyond the five minute data
			TheValues.erase(TheValues.begin()); // get rid of the first element
		}
		else if (graph == GraphType::weekly)
		{
			TheValues.erase(TheValues.begin()); // get rid of the first element
			std::vector<Govee_Temp> TempValues;
			for (auto iter = TheValues.begin(); iter != TheValues.end(); iter++)
			{
				struct tm UTC;
				if (0 != gmtime_r(&iter->Time, &UTC))
				{
					if ((UTC.tm_min == 0) || (UTC.tm_min == 30))
						TempValues.push_back(*iter);
				}
			}
			TheValues.resize(TempValues.size());
			std::copy(TempValues.begin(), TempValues.end(), TheValues.begin());
		}
		else if (graph == GraphType::monthly)
		{
			TheValues.erase(TheValues.begin()); // get rid of the first element
			std::vector<Govee_Temp> TempValues;
			for (auto iter = TheValues.begin(); iter != TheValues.end(); iter++)
			{
				struct tm UTC;
				if (0 != gmtime_r(&iter->Time, &UTC))
				{
					if ((UTC.tm_hour % 2 == 0) && (UTC.tm_min == 0))
						TempValues.push_back(*iter);
				}
			}
			TheValues.resize(TempValues.size());
			std::copy(TempValues.begin(), TempValues.end(), TheValues.begin());
		}
		else if (graph == GraphType::yearly)
		{
			TheValues.erase(TheValues.begin()); // get rid of the first element
			std::vector<Govee_Temp> TempValues;
			for (auto iter = TheValues.begin(); iter != TheValues.end(); iter++)
			{
				struct tm UTC;
				if (0 != gmtime_r(&iter->Time, &UTC))
				{
					if ((UTC.tm_hour == 0) && (UTC.tm_min == 0))
						TempValues.push_back(*iter);
				}
			}
			TheValues.resize(TempValues.size());
			std::copy(TempValues.begin(), TempValues.end(), TheValues.begin());
		}
	}
}
// Returns a curated vector of data points specific to the requested graph type from the internal memory structure that fakes the structure of a real MRTG log file on disk. 
// This is useful for generating SVG files without having to read from disk, but it also allows for more flexibility in how the data is stored in memory and how it can be manipulated before being used to generate SVG files.
template <typename T> void ReadMRTGData(const std::vector<T>& MRTGLog, std::vector<T>& TheValues, const GraphType graph = GraphType::daily)
{
	if (!MRTGLog.empty())
	{
		auto DaySampleFirst = MRTGLog.begin() + 2;
		auto DaySampleLast = MRTGLog.begin() + 1 + DAY_COUNT;
		auto WeekSampleFirst = MRTGLog.begin() + 2 + DAY_COUNT;
		auto WeekSampleLast = MRTGLog.begin() + 1 + DAY_COUNT + WEEK_COUNT;
		auto MonthSampleFirst = MRTGLog.begin() + 2 + DAY_COUNT + WEEK_COUNT;
		auto MonthSampleLast = MRTGLog.begin() + 1 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT;
		auto YearSampleFirst = MRTGLog.begin() + 2 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT;
		auto YearSampleLast = MRTGLog.begin() + 1 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT + YEAR_COUNT;
		if (graph == GraphType::daily)
		{
			TheValues.resize(DAY_COUNT);
			std::copy(DaySampleFirst, DaySampleLast, TheValues.begin());
			auto iter = TheValues.begin();
			while (iter->IsValid() && (iter != TheValues.end()))
				iter++;
			TheValues.resize(iter - TheValues.begin());
			TheValues.begin()->Time = MRTGLog.begin()->Time; //HACK: include the most recent time sample
		}
		else if (graph == GraphType::weekly)
		{
			TheValues.resize(WEEK_COUNT);
			std::copy(WeekSampleFirst, WeekSampleLast, TheValues.begin());
			auto iter = TheValues.begin();
			while (iter->IsValid() && (iter != TheValues.end()))
				iter++;
			TheValues.resize(iter - TheValues.begin());
		}
		else if (graph == GraphType::monthly)
		{
			TheValues.resize(MONTH_COUNT);
			std::copy(MonthSampleFirst, MonthSampleLast, TheValues.begin());
			auto iter = TheValues.begin();
			while (iter->IsValid() && (iter != TheValues.end()))
				iter++;
			TheValues.resize(iter - TheValues.begin());
		}
		else if (graph == GraphType::yearly)
		{
			TheValues.resize(YEAR_COUNT);
			std::copy(YearSampleFirst, YearSampleLast, TheValues.begin());
			auto iter = TheValues.begin();
			while (iter->IsValid() && (iter != TheValues.end()))
				iter++;
			TheValues.resize(iter - TheValues.begin());
		}
	}
}
// Interesting ideas about SVG and possible tools to look at: https://blog.usejournal.com/of-svg-minification-and-gzip-21cd26a5d007
// Tools Mentioned: svgo gzthermal https://github.com/subzey/svg-gz-supplement/
// Takes a curated vector of data points for a specific graph type and writes a SVG file to disk.
template <typename T> void WriteSVG(const std::vector<T>& TheValues, const std::filesystem::path& SVGFileName, const std::string& Title = "", const GraphType graph = GraphType::daily, const bool Fahrenheit = true, const bool DrawBattery = false, const bool MinMax = false)
{
	if (!TheValues.empty())
	{
		// By declaring these items here, I'm then basing all my other dimensions on these
		const std::size_t SVGWidth(500);
		const std::size_t SVGHeight(135);
		const std::size_t FontSize(12);
		const std::size_t TickSize(2);
		std::size_t GraphWidth = SVGWidth - (FontSize * 5);
		struct stat64 SVGStat({0});	// Zero the stat64 structure on allocation
		if (-1 == stat64(SVGFileName.c_str(), &SVGStat))
			if (ConsoleVerbosity > 3)
				std::cout << "[" << getTimeISO8601(true) << "] " << std::strerror(errno) << ": " << SVGFileName << std::endl;
		if (TheValues.begin()->Time > SVGStat.st_mtim.tv_sec)	// only write the file if we have new data
		{
			std::ofstream SVGFile(SVGFileName);
			if (SVGFile.is_open())
			{
				if (ConsoleVerbosity > 0)
					std::cout << "[" << getTimeISO8601(true) << "] Writing: " << SVGFileName.string() << " With Title: " << Title << std::endl;
				else
					std::cerr << "Writing: " << SVGFileName.string() << " With Title: " << Title << std::endl;
				std::ostringstream tempOString;
				tempOString << "Temperature (" << std::fixed << std::setprecision(1) << TheValues[0].GetTemperature(Fahrenheit) << "\u00B0" << (Fahrenheit ? "F)" : "C)");
				const std::string YLegendTemperature(tempOString.str());
				tempOString.str("");
				tempOString << "Humidity (" << std::fixed << std::setprecision(1) << TheValues[0].GetHumidity() << "%)";
				const std::string YLegendHumidity(tempOString.str());
				tempOString.str("");
				tempOString << "Battery (" << TheValues[0].GetBattery() << "%)";
				const std::string YLegendBattery(tempOString.str());
				tempOString.str("");
				tempOString << "Pressure (" << std::fixed << std::setprecision(1) << TheValues[0].GetPressure() << " hPa)";
				const std::string YLegendPressure(tempOString.str());
				int GraphTop = FontSize + TickSize;
				int GraphBottom = SVGHeight - GraphTop;
				int GraphRight = SVGWidth - GraphTop;
				double TempMin = DBL_MAX;
				double TempMax = -DBL_MAX;
				double HumiMin = DBL_MAX;
				double HumiMax = -DBL_MAX;
				double PressureMin = DBL_MAX;
				double PressureMax = -DBL_MAX;
				if (MinMax)
					for (auto index = std::size_t(0); index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
					{
						TempMin = std::min(TempMin, TheValues[index].GetTemperatureMin(Fahrenheit));
						TempMax = std::max(TempMax, TheValues[index].GetTemperatureMax(Fahrenheit));
						HumiMin = std::min(HumiMin, TheValues[index].GetHumidityMin());
						HumiMax = std::max(HumiMax, TheValues[index].GetHumidityMax());
						PressureMin = std::min(PressureMin, TheValues[index].GetPressureMin());
						PressureMax = std::max(PressureMax, TheValues[index].GetPressureMax());
					}
				else
					for (auto index = std::size_t(0); index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
					{
						TempMin = std::min(TempMin, TheValues[index].GetTemperature(Fahrenheit));
						TempMax = std::max(TempMax, TheValues[index].GetTemperature(Fahrenheit));
						HumiMin = std::min(HumiMin, TheValues[index].GetHumidity());
						HumiMax = std::max(HumiMax, TheValues[index].GetHumidity());
						PressureMin = std::min(PressureMin, TheValues[index].GetPressure());
						PressureMax = std::max(PressureMax, TheValues[index].GetPressure());
					}
				const bool DrawHumidity = (HumiMax - HumiMin) > 0.1;
				if (DrawHumidity)
				{
					GraphWidth -= FontSize * 2;
					GraphRight -= FontSize + TickSize * 2;
				}
				if (DrawBattery)
					GraphWidth -= FontSize;
				const double MinPressureDifferential = 4.0;
				const bool DrawPressure = PressureMax - PressureMin > MinPressureDifferential;
				if (DrawPressure)
				{
					// Space for legend to be drawn on the right of the graph plus space for one more legend line on the left.
					GraphWidth -= FontSize;
					// I took the next line out because I'm drawing pressure ledgend over the graph surface instead of to the right of the graph, so I don't need to make extra space on the right side of the graph for the legend. This also allows me to use more of the graph surface for drawing the pressure line which is helpful because the pressure differential is often small and can be hard to see if I don't use as much of the graph surface as possible.
					//GraphRight -= FontSize + TickSize * 2;
				}
				int GraphLeft = GraphRight - GraphWidth;
				int GraphVerticalDivision = (GraphBottom - GraphTop) / 4;

				const double TempVerticalDivision = (TempMax - TempMin) / 4;
				const double TempVerticalFactor = (GraphBottom - GraphTop) / (TempMax - TempMin);
				const double HumiVerticalDivision = (HumiMax - HumiMin) / 4;
				const double HumiVerticalFactor = (GraphBottom - GraphTop) / (HumiMax - HumiMin);
				const double PressureVerticalDivision = (PressureMax - PressureMin) / 4;
				const double PressureVerticalFactor = (GraphBottom - GraphTop) / (PressureMax - PressureMin);
				int FreezingLine = 0; // outside the range of the graph
				if (Fahrenheit)
				{
					if ((TempMin < 32) && (32 < TempMax))
						FreezingLine = int(((TempMax - 32.0) * TempVerticalFactor)) + GraphTop;
				}
				else
				{
					if ((TempMin < 0) && (0 < TempMax))
						FreezingLine = int((TempMax * TempVerticalFactor)) + GraphTop;
				}

				SVGFile << "<?xml version=\"1.0\" encoding=\"utf-8\" standalone=\"no\"?>" << std::endl;
				SVGFile << "<svg xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\" width=\"" << SVGWidth << "\" height=\"" << SVGHeight << "\">" << std::endl;
				SVGFile << "\t<!-- Created by: " << ProgramVersionString << " -->" << std::endl;
				SVGFile << "\t<clipPath id=\"GraphRegion\"><polygon points=\"" << GraphLeft << "," << GraphTop << " " << GraphRight << "," << GraphTop << " " << GraphRight << "," << GraphBottom << " " << GraphLeft << "," << GraphBottom << "\" /></clipPath>" << std::endl;
				SVGFile << "\t<style>" << std::endl;
				SVGFile << "\t\ttext { font-family: sans-serif; font-size: " << FontSize << "px; fill: dimgrey; }" << std::endl;
				SVGFile << "\t\tline { stroke: dimgrey; }" << std::endl;
				SVGFile << "\t\tpolygon { fill-opacity: 0.5; }" << std::endl;
				if (DrawPressure)
					SVGFile << "\t\t.barometer-label { font-family: Georgia, serif; font-style: italic; font-size: " << int(PressureVerticalFactor * 10) << "px; opacity: 0.5; clip-path: url(#GraphRegion); text-anchor: middle; dominant-baseline: middle; }" << std::endl;
#ifdef _DARK_STYLE_
				SVGFile << "\t@media only screen and (prefers-color-scheme: dark) {" << std::endl;
				SVGFile << "\t\ttext { fill: grey; }" << std::endl;
				SVGFile << "\t\tline { stroke: grey; }" << std::endl;
				SVGFile << "\t}" << std::endl;
#endif // _DARK_STYLE_
				SVGFile << "\t</style>" << std::endl;
#ifdef DEBUG
				SVGFile << "<!-- HumiMax: " << HumiMax << " -->" << std::endl;
				SVGFile << "<!-- HumiMin: " << HumiMin << " -->" << std::endl;
				SVGFile << "<!-- HumiVerticalFactor: " << HumiVerticalFactor << " -->" << std::endl;
#endif // DEBUG
				SVGFile << "\t<rect style=\"fill-opacity:0;stroke:grey;stroke-width:2\" width=\"" << SVGWidth << "\" height=\"" << SVGHeight << "\" />" << std::endl;

				// Legend Text
				int LegendIndex = 1;
				SVGFile << "\t<text x=\"" << GraphLeft << "\" y=\"" << GraphTop - 2 << "\">" << Title << "</text>" << std::endl;
				SVGFile << "\t<text style=\"text-anchor:end\" x=\"" << GraphRight << "\" y=\"" << GraphTop - 2 << "\">" << timeToExcelLocal(TheValues[0].Time) << "</text>" << std::endl;
				SVGFile << "\t<text style=\"fill:blue;text-anchor:middle\" x=\"" << FontSize * LegendIndex << "\" y=\"50%\" transform=\"rotate(270 " << FontSize * LegendIndex << "," << (GraphTop + GraphBottom) / 2 << ")\">" << YLegendTemperature << "</text>" << std::endl;
				if (DrawHumidity)
				{
					LegendIndex++;
					SVGFile << "\t<text style=\"fill:green;text-anchor:middle\" x=\"" << FontSize * LegendIndex << "\" y=\"50%\" transform=\"rotate(270 " << FontSize * LegendIndex << "," << (GraphTop + GraphBottom) / 2 << ")\">" << YLegendHumidity << "</text>" << std::endl;
				}
				if (DrawPressure)
				{
					LegendIndex++;
					SVGFile << "\t<text style=\"fill:purple;text-anchor:middle\" x=\"" << FontSize * LegendIndex << "\" y=\"50%\" transform=\"rotate(270 " << FontSize * LegendIndex << "," << (GraphTop + GraphBottom) / 2 << ")\">" << YLegendPressure << "</text>" << std::endl;
				}
				if (DrawBattery)
				{
					LegendIndex++;
					SVGFile << "\t<text style=\"fill:OrangeRed\" text-anchor=\"middle\" x=\"" << FontSize * LegendIndex << "\" y=\"50%\" transform=\"rotate(270 " << FontSize * LegendIndex << "," << (GraphTop + GraphBottom) / 2 << ")\">" << YLegendBattery << "</text>" << std::endl;
				}
				if (DrawHumidity)
				{
					if (MinMax)
					{
						SVGFile << "\t<!-- Humidity Max -->" << std::endl;
						SVGFile << "\t<polygon style=\"fill:lime;stroke:green;clip-path:url(#GraphRegion)\" points=\"";
						SVGFile << GraphLeft + 1 << "," << GraphBottom - 1 << " ";
						for (auto index = std::size_t(0); index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
							SVGFile << index + GraphLeft << "," << int(((HumiMax - TheValues[index].GetHumidityMax()) * HumiVerticalFactor) + GraphTop) << " ";
						if (GraphWidth < TheValues.size())
							SVGFile << GraphRight - 1 << "," << GraphBottom - 1;
						else
							SVGFile << GraphRight - (GraphWidth - TheValues.size()) << "," << GraphBottom - 1;
						SVGFile << "\" />" << std::endl;
						SVGFile << "\t<!-- Humidity Min -->" << std::endl;
						SVGFile << "\t<polygon style=\"fill:lime;stroke:green;clip-path:url(#GraphRegion)\" points=\"";
						SVGFile << GraphLeft + 1 << "," << GraphBottom - 1 << " ";
						for (auto index = std::size_t(0); index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
							SVGFile << index + GraphLeft << "," << int(((HumiMax - TheValues[index].GetHumidityMin()) * HumiVerticalFactor) + GraphTop) << " ";
						if (GraphWidth < TheValues.size())
							SVGFile << GraphRight - 1 << "," << GraphBottom - 1;
						else
							SVGFile << GraphRight - (GraphWidth - TheValues.size()) << "," << GraphBottom - 1;
						SVGFile << "\" />" << std::endl;
					}
					else
					{
						// Humidity Graphic as a Filled polygon
						SVGFile << "\t<!-- Humidity -->" << std::endl;
						SVGFile << "\t<polygon style=\"fill:lime;stroke:green;clip-path:url(#GraphRegion)\" points=\"";
						SVGFile << GraphLeft + 1 << "," << GraphBottom - 1 << " ";
						for (auto index = std::size_t(0); index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
							SVGFile << index + GraphLeft << "," << int(((HumiMax - TheValues[index].GetHumidity()) * HumiVerticalFactor) + GraphTop) << " ";
						if (GraphWidth < TheValues.size())
							SVGFile << GraphRight - 1 << "," << GraphBottom - 1;
						else
							SVGFile << GraphRight - (GraphWidth - TheValues.size()) << "," << GraphBottom - 1;
						SVGFile << "\" />" << std::endl;
					}
				}

				// Top Line
				SVGFile << "\t<line x1=\"" << GraphLeft - TickSize << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphRight + TickSize << "\" y2=\"" << GraphTop << "\"/>" << std::endl;
				SVGFile << "\t<text style=\"fill:blue;text-anchor:end;dominant-baseline:middle\" x=\"" << GraphLeft - TickSize << "\" y=\"" << GraphTop << "\">" << std::fixed << std::setprecision(1) << TempMax << "</text>" << std::endl;
				if (DrawHumidity)
					SVGFile << "\t<text style=\"fill:green;dominant-baseline:middle\" x=\"" << GraphRight + TickSize << "\" y=\"" << GraphTop << "\">" << std::fixed << std::setprecision(1) << HumiMax << "</text>" << std::endl;
				if (DrawPressure)
					SVGFile << "\t<text style=\"fill:purple;text-anchor:end;dominant-baseline:middle\" x=\"" << GraphRight + TickSize << "\" y=\"" << GraphTop << "\">" << std::fixed << std::setprecision(1) << PressureMax << "</text>" << std::endl;

				// Bottom Line
				SVGFile << "\t<line x1=\"" << GraphLeft - TickSize << "\" y1=\"" << GraphBottom << "\" x2=\"" << GraphRight + TickSize << "\" y2=\"" << GraphBottom << "\"/>" << std::endl;
				SVGFile << "\t<text style=\"fill:blue;text-anchor:end;dominant-baseline:middle\" x=\"" << GraphLeft - TickSize << "\" y=\"" << GraphBottom << "\">" << std::fixed << std::setprecision(1) << TempMin << "</text>" << std::endl;
				if (DrawHumidity)
					SVGFile << "\t<text style=\"fill:green;dominant-baseline:middle\" x=\"" << GraphRight + TickSize << "\" y=\"" << GraphBottom << "\">" << std::fixed << std::setprecision(1) << HumiMin << "</text>" << std::endl;
				if (DrawPressure)
					SVGFile << "\t<text style=\"fill:purple;text-anchor:end;dominant-baseline:middle\" x=\"" << GraphRight + TickSize << "\" y=\"" << GraphBottom << "\">" << std::fixed << std::setprecision(1) << PressureMin << "</text>" << std::endl;


				// Left Line
				SVGFile << "\t<line x1=\"" << GraphLeft << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphLeft << "\" y2=\"" << GraphBottom << "\"/>" << std::endl;

				// Right Line
				SVGFile << "\t<line x1=\"" << GraphRight << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphRight << "\" y2=\"" << GraphBottom << "\"/>" << std::endl;

				// Vertical Division Dashed Lines
				for (auto index = 1; index < 4; index++)
				{
					SVGFile << "\t<line style=\"stroke-dasharray:1\" x1=\"" << GraphLeft - TickSize << "\" y1=\"" << GraphTop + (GraphVerticalDivision * index) << "\" x2=\"" << GraphRight + TickSize << "\" y2=\"" << GraphTop + (GraphVerticalDivision * index) << "\" />" << std::endl;
					SVGFile << "\t<text style=\"fill:blue;text-anchor:end;dominant-baseline:middle\" x=\"" << GraphLeft - TickSize << "\" y=\"" << GraphTop + (GraphVerticalDivision * index) << "\">" << std::fixed << std::setprecision(1) << TempMax - (TempVerticalDivision * index) << "</text>" << std::endl;
					if (DrawHumidity)
						SVGFile << "\t<text style=\"fill:green;dominant-baseline:middle\" x=\"" << GraphRight + TickSize << "\" y=\"" << GraphTop + (GraphVerticalDivision * index) << "\">" << std::fixed << std::setprecision(1) << HumiMax - (HumiVerticalDivision * index) << "</text>" << std::endl;
					if (DrawPressure)
						SVGFile << "\t<text style=\"fill:purple;text-anchor:end;dominant-baseline:middle\" x=\"" << GraphRight + TickSize << "\" y=\"" << GraphTop + (GraphVerticalDivision * index) << "\">" << std::fixed << std::setprecision(1) << PressureMax - (PressureVerticalDivision * index) << "</text>" << std::endl;
				}

				// Horizontal Line drawn at the freezing point
				if ((GraphTop < FreezingLine) && (FreezingLine < GraphBottom))
				{
					SVGFile << "\t<!-- FreezingLine = " << FreezingLine << " -->" << std::endl;
					SVGFile << "\t<line style=\"fill:red;stroke:red;stroke-dasharray:1\" x1=\"" << GraphLeft - TickSize << "\" y1=\"" << FreezingLine << "\" x2=\"" << GraphRight + TickSize << "\" y2=\"" << FreezingLine << "\" />" << std::endl;
				}

				// Horizontal Division Dashed Lines
				for (auto index = std::size_t(0); index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
				{
					struct tm UTC;
					if (0 != localtime_r(&TheValues[index].Time, &UTC))
					{
						if (graph == GraphType::daily)
						{
							if (UTC.tm_min == 0)
							{
								if (UTC.tm_hour == 0)
									SVGFile << "\t<line style=\"stroke:red\" x1=\"" << GraphLeft + index << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphLeft + index << "\" y2=\"" << GraphBottom + TickSize << "\" />" << std::endl;
								else
									SVGFile << "\t<line style=\"stroke-dasharray:1\" x1=\"" << GraphLeft + index << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphLeft + index << "\" y2=\"" << GraphBottom + TickSize << "\" />" << std::endl;
								if (UTC.tm_hour % 2 == 0)
									SVGFile << "\t<text style=\"text-anchor:middle\" x=\"" << GraphLeft + index << "\" y=\"" << SVGHeight - 2 << "\">" << UTC.tm_hour << "</text>" << std::endl;
							}
						}
						else if (graph == GraphType::weekly)
						{
							const std::string Weekday[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
							if ((UTC.tm_hour == 0) && (UTC.tm_min == 0))
							{
								if (UTC.tm_wday == 0)
									SVGFile << "\t<line style=\"stroke:red\" x1=\"" << GraphLeft + index << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphLeft + index << "\" y2=\"" << GraphBottom + TickSize << "\" />" << std::endl;
								else
									SVGFile << "\t<line style=\"stroke-dasharray:1\" x1=\"" << GraphLeft + index << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphLeft + index << "\" y2=\"" << GraphBottom + TickSize << "\" />" << std::endl;
							}
							else if ((UTC.tm_hour == 12) && (UTC.tm_min == 0))
								SVGFile << "\t<text style=\"text-anchor:middle\" x=\"" << GraphLeft + index << "\" y=\"" << SVGHeight - 2 << "\">" << Weekday[UTC.tm_wday] << "</text>" << std::endl;
						}
						else if (graph == GraphType::monthly)
						{
							if ((UTC.tm_mday == 1) && (UTC.tm_hour == 0) && (UTC.tm_min == 0))
								SVGFile << "\t<line style=\"stroke:red\" x1=\"" << GraphLeft + index << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphLeft + index << "\" y2=\"" << GraphBottom + TickSize << "\" />" << std::endl;
							if ((UTC.tm_wday == 0) && (UTC.tm_hour == 0) && (UTC.tm_min == 0))
								SVGFile << "\t<line style=\"stroke-dasharray:1\" x1=\"" << GraphLeft + index << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphLeft + index << "\" y2=\"" << GraphBottom + TickSize << "\" />" << std::endl;
							else if ((UTC.tm_wday == 3) && (UTC.tm_hour == 12) && (UTC.tm_min == 0))
								SVGFile << "\t<text style=\"text-anchor:middle\" x=\"" << GraphLeft + index << "\" y=\"" << SVGHeight - 2 << "\">Week " << UTC.tm_yday / 7 + 1 << "</text>" << std::endl;
						}
						else if (graph == GraphType::yearly)
						{
							const std::string Month[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
							if ((UTC.tm_yday == 0) && (UTC.tm_mday == 1) && (UTC.tm_hour == 0) && (UTC.tm_min == 0))
								SVGFile << "\t<line style=\"stroke:red\" x1=\"" << GraphLeft + index << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphLeft + index << "\" y2=\"" << GraphBottom + TickSize << "\" />" << std::endl;
							else if ((UTC.tm_mday == 1) && (UTC.tm_hour == 0) && (UTC.tm_min == 0))
								SVGFile << "\t<line style=\"stroke-dasharray:1\" x1=\"" << GraphLeft + index << "\" y1=\"" << GraphTop << "\" x2=\"" << GraphLeft + index << "\" y2=\"" << GraphBottom + TickSize << "\" />" << std::endl;
							else if ((UTC.tm_mday == 15) && (UTC.tm_hour == 0) && (UTC.tm_min == 0))
								SVGFile << "\t<text style=\"text-anchor:middle\" x=\"" << GraphLeft + index << "\" y=\"" << SVGHeight - 2 << "\">" << Month[UTC.tm_mon] << "</text>" << std::endl;
						}
					}
				}

				// Directional Arrow
				SVGFile << "\t<polygon style=\"fill:red;stroke:red;fill-opacity:1;\" points=\"" << GraphLeft - 3 << "," << GraphBottom << " " << GraphLeft + 3 << "," << GraphBottom - 3 << " " << GraphLeft + 3 << "," << GraphBottom + 3 << "\" />" << std::endl;

				if (MinMax)
				{
					// Pressure Values as a filled polygon showing the minimum and maximum
					if (DrawPressure)
					{
						SVGFile << "\t<!-- Pressure MinMax -->" << std::endl;
						SVGFile << "\t<polygon style=\"fill:purple;stroke:purple;clip-path:url(#GraphRegion)\" points=\"";
						for (auto index = 1; index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
							SVGFile << index + GraphLeft << "," << int(((PressureMax - TheValues[index].GetPressureMax()) * PressureVerticalFactor) + GraphTop) << " ";
						for (auto index = (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()) - 1; index > 0; index--)
							SVGFile << index + GraphLeft << "," << int(((PressureMax - TheValues[index].GetPressureMin()) * PressureVerticalFactor) + GraphTop) << " ";
						SVGFile << "\" />" << std::endl;
					}
					// Temperature Values as a filled polygon showing the minimum and maximum
					SVGFile << "\t<!-- Temperature MinMax -->" << std::endl;
					SVGFile << "\t<polygon style=\"fill:blue;stroke:blue;clip-path:url(#GraphRegion)\" points=\"";
					for (auto index = std::size_t(1); index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
						SVGFile << index + GraphLeft << "," << int(((TempMax - TheValues[index].GetTemperatureMax(Fahrenheit)) * TempVerticalFactor) + GraphTop) << " ";
					for (auto index = (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()) - 1; index > 0; index--)
						SVGFile << index + GraphLeft << "," << int(((TempMax - TheValues[index].GetTemperatureMin(Fahrenheit)) * TempVerticalFactor) + GraphTop) << " ";
					SVGFile << "\" />" << std::endl;
				}
				else
				{
					// Pressure Values as a continuous line
					if (DrawPressure)
					{
						SVGFile << "\t<!-- Pressure -->" << std::endl;
						SVGFile << "\t<polyline style=\"fill:none;stroke:purple;clip-path:url(#GraphRegion)\" points=\"";
						for (auto index = 1; index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
							SVGFile << index + GraphLeft << "," << int(((PressureMax - TheValues[index].GetPressure()) * PressureVerticalFactor) + GraphTop) << " ";
						SVGFile << "\" />" << std::endl;
					}
					// Temperature Values as a continuous line
					SVGFile << "\t<!-- Temperature -->" << std::endl;
					SVGFile << "\t<polyline style=\"fill:none;stroke:blue;clip-path:url(#GraphRegion)\" points=\"";
					for (auto index = std::size_t(1); index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
						SVGFile << index + GraphLeft << "," << int(((TempMax - TheValues[index].GetTemperature(Fahrenheit)) * TempVerticalFactor) + GraphTop) << " ";
					SVGFile << "\" />" << std::endl;
				}

				// Battery Values as a continuous line
				if (DrawBattery)
				{
					SVGFile << "\t<!-- Battery -->" << std::endl;
					double BatteryVerticalFactor = (GraphBottom - GraphTop) / 100.0;
					SVGFile << "\t<polyline style=\"fill:none;stroke:OrangeRed;clip-path:url(#GraphRegion)\" points=\"";
					for (auto index = std::size_t(1); index < (GraphWidth < TheValues.size() ? GraphWidth : TheValues.size()); index++)
						SVGFile << index + GraphLeft << "," << int(((100 - TheValues[index].GetBattery()) * BatteryVerticalFactor) + GraphTop) << " ";
					SVGFile << "\" />" << std::endl;
				}

				if (DrawPressure)
					if (graph != GraphType::daily) // this text was way too busy on the daily graph
					{
						SVGFile << "\t<text class=\"barometer-label\" x=\"50%\" y=\"" << int(((PressureMax - 974) * PressureVerticalFactor) + GraphTop) << "\">Rain</text>" << std::endl;
						SVGFile << "\t<text class=\"barometer-label\" x=\"50%\" y=\"" << int(((PressureMax - 999) * PressureVerticalFactor) + GraphTop) << "\">Change</text>" << std::endl;
						SVGFile << "\t<text class=\"barometer-label\" x=\"50%\" y=\"" << int(((PressureMax - 1024) * PressureVerticalFactor) + GraphTop) << "\">Fair</text>" << std::endl;
					}

				SVGFile << "</svg>" << std::endl;
				SVGFile.close();
				struct utimbuf SVGut({ 0 });
				SVGut.actime = TheValues.begin()->Time;
				SVGut.modtime = TheValues.begin()->Time;
				utime(SVGFileName.c_str(), &SVGut);
			}
		}
	}
}
// Takes a Bluetooth address and current datapoint and updates the mapped structure in memory simulating the contents of a MRTG log file.
template <typename T> void UpdateMRTGData(const bdaddr_t& TheAddress, const T& TheValue, std::map<bdaddr_t, std::vector<T>>& MRTGLogs)
{
	if (TheValue.IsValid())	// Sanity Check
	{
		std::vector<T> foo;
		auto ret = MRTGLogs.insert(std::pair<bdaddr_t, std::vector<T>>(TheAddress, foo));
		std::vector<T>& FakeMRTGFile = ret.first->second;
		if (FakeMRTGFile.empty())
		{
			FakeMRTGFile.resize(2 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT + YEAR_COUNT);
			FakeMRTGFile[0] = TheValue;	// current value
			FakeMRTGFile[1] = TheValue;
			for (auto index = std::size_t(0); index < DAY_COUNT; index++)
				FakeMRTGFile[index + 2].Time = FakeMRTGFile[index + 1].Time - DAY_SAMPLE;
			for (auto index = std::size_t(0); index < WEEK_COUNT; index++)
				FakeMRTGFile[index + 2 + DAY_COUNT].Time = FakeMRTGFile[index + 1 + DAY_COUNT].Time - WEEK_SAMPLE;
			for (auto index = std::size_t(0); index < MONTH_COUNT; index++)
				FakeMRTGFile[index + 2 + DAY_COUNT + WEEK_COUNT].Time = FakeMRTGFile[index + 1 + DAY_COUNT + WEEK_COUNT].Time - MONTH_SAMPLE;
			for (auto index = std::size_t(0); index < YEAR_COUNT; index++)
				FakeMRTGFile[index + 2 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT].Time = FakeMRTGFile[index + 1 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT].Time - YEAR_SAMPLE;
		}
		else
		{
			if (TheValue.Time > FakeMRTGFile[0].Time)
			{
				FakeMRTGFile[0] = TheValue;	// current value
				FakeMRTGFile[1] += TheValue; // averaged value up to DAY_SAMPLE size
			}
		}
		bool ZeroAccumulator = false;
		auto DaySampleFirst = FakeMRTGFile.begin() + 2;
		auto DaySampleLast = FakeMRTGFile.begin() + 1 + DAY_COUNT;
		auto WeekSampleFirst = FakeMRTGFile.begin() + 2 + DAY_COUNT;
		auto WeekSampleLast = FakeMRTGFile.begin() + 1 + DAY_COUNT + WEEK_COUNT;
		auto MonthSampleFirst = FakeMRTGFile.begin() + 2 + DAY_COUNT + WEEK_COUNT;
		auto MonthSampleLast = FakeMRTGFile.begin() + 1 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT;
		auto YearSampleFirst = FakeMRTGFile.begin() + 2 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT;
		auto YearSampleLast = FakeMRTGFile.begin() + 1 + DAY_COUNT + WEEK_COUNT + MONTH_COUNT + YEAR_COUNT;
		// For every time difference between FakeMRTGFile[1] and FakeMRTGFile[2] that's greater than DAY_SAMPLE we shift that data towards the back.
		while (difftime(FakeMRTGFile[1].Time, DaySampleFirst->Time) > DAY_SAMPLE)
		{
			ZeroAccumulator = true;
			// shuffle all the day samples toward the end
			std::copy_backward(DaySampleFirst, DaySampleLast - 1, DaySampleLast);
			*DaySampleFirst = FakeMRTGFile[1];
			DaySampleFirst->NormalizeTime(T::granularity::day);
			if (difftime(DaySampleFirst->Time, (DaySampleFirst + 1)->Time) > DAY_SAMPLE)
				DaySampleFirst->Time = (DaySampleFirst + 1)->Time + DAY_SAMPLE;
			if (DaySampleFirst->GetTimeGranularity() == T::granularity::year)
			{
				if (ConsoleVerbosity > 5)
					std::cout << "[" << getTimeISO8601(true) << "] shuffling year " << timeToExcelLocal(DaySampleFirst->Time) << " > " << timeToExcelLocal(YearSampleFirst->Time) << std::endl;
				// shuffle all the year samples toward the end
				std::copy_backward(YearSampleFirst, YearSampleLast - 1, YearSampleLast);
				*YearSampleFirst = T();
				for (auto iter = DaySampleFirst; (iter->IsValid() && ((iter - DaySampleFirst) < (12 * 24))); iter++) // One Day of day samples
					*YearSampleFirst += *iter;
			}
			if ((DaySampleFirst->GetTimeGranularity() == T::granularity::year) ||
				(DaySampleFirst->GetTimeGranularity() == T::granularity::month))
			{
				if (ConsoleVerbosity > 5)
					std::cout << "[" << getTimeISO8601(true) << "] shuffling month " << timeToExcelLocal(DaySampleFirst->Time) << std::endl;
				// shuffle all the month samples toward the end
				std::copy_backward(MonthSampleFirst, MonthSampleLast - 1, MonthSampleLast);
				*MonthSampleFirst = T();
				for (auto iter = DaySampleFirst; (iter->IsValid() && ((iter - DaySampleFirst) < (12 * 2))); iter++) // two hours of day samples
					*MonthSampleFirst += *iter;
			}
			if ((DaySampleFirst->GetTimeGranularity() == T::granularity::year) ||
				(DaySampleFirst->GetTimeGranularity() == T::granularity::month) ||
				(DaySampleFirst->GetTimeGranularity() == T::granularity::week))
			{
				if (ConsoleVerbosity > 5)
					std::cout << "[" << getTimeISO8601(true) << "] shuffling week " << timeToExcelLocal(DaySampleFirst->Time) << std::endl;
				// shuffle all the month samples toward the end
				std::copy_backward(WeekSampleFirst, WeekSampleLast - 1, WeekSampleLast);
				*WeekSampleFirst = T();
				for (auto iter = DaySampleFirst; (iter->IsValid() && ((iter - DaySampleFirst) < 6)); iter++) // Half an hour of day samples
					*WeekSampleFirst += *iter;
			}
		}
		if (ZeroAccumulator)
		{
			FakeMRTGFile[1] = T();
		}
	}
}
void ReadLoggedData(const std::filesystem::path& filename)
{
	const std::regex ModifiedBluetoothAddressRegex("[[:xdigit:]]{12}");
	std::smatch BluetoothAddressInFilename;
	std::string Stem(filename.stem().string());
	if (std::regex_search(Stem, BluetoothAddressInFilename, ModifiedBluetoothAddressRegex))
	{
		bdaddr_t TheBlueToothAddress(string2ba(BluetoothAddressInFilename.str()));

		// Only read the file if it's newer than what we may have cached
		bool bReadFile = true;
		struct stat64 FileStat({ 0 });
		if (0 == stat64(filename.c_str(), &FileStat))	// returns 0 if the file-status information is obtained
		{
			auto it1 = GoveeMRTGLogs.find(TheBlueToothAddress);
			if (it1 != GoveeMRTGLogs.end())
				if (!it1->second.empty())
					if (FileStat.st_mtim.tv_sec < (it1->second.begin()->Time))	// only read the file if it more recent than existing data
						bReadFile = false;
			auto it2 = RuuviMRTGLogs.find(TheBlueToothAddress);
			if (it2 != RuuviMRTGLogs.end())
				if (!it2->second.empty())
					if (FileStat.st_mtim.tv_sec < (it2->second.begin()->Time))	// only read the file if it more recent than existing data
						bReadFile = false;
		}

		if (bReadFile)
		{
			if (ConsoleVerbosity > 0)
				std::cout << "[" << getTimeISO8601(true) << "] Reading: " << filename.string() << std::endl;
			else
				std::cerr << "Reading: " << filename.string() << std::endl;
			std::ifstream TheFile(filename);
			if (TheFile.is_open())
			{
				ThermometerType CacheThermometerType = ThermometerType::Unknown;
				if (AllThermometers.find(TheBlueToothAddress) != AllThermometers.end())
					CacheThermometerType = AllThermometers[TheBlueToothAddress];

				std::vector<std::string> SortableFile;
				std::string RawLine;
				while (std::getline(TheFile, RawLine))
					SortableFile.push_back(RawLine);
				TheFile.close();
				sort(SortableFile.begin(), SortableFile.end());
				const std::regex GoveeFileRegex("gvh-[[:xdigit:]]{12}-[[:digit:]]{4}-[[:digit:]]{2}.txt");
				const std::regex RuuviFileRegex("ruuvi-[[:xdigit:]]{12}-[[:digit:]]{4}-[[:digit:]]{2}.txt");
				if (std::regex_match(filename.filename().string(), GoveeFileRegex))
					for (auto const& SortedLine : SortableFile)
					{
						Govee_Temp TheValue(SortedLine);
						if (TheValue.GetModel() == ThermometerType::Unknown)
							TheValue.SetModel(CacheThermometerType);
						if (TheValue.IsValid())
							UpdateMRTGData(TheBlueToothAddress, TheValue, GoveeMRTGLogs);
					}
				else if (std::regex_match(filename.filename().string(), RuuviFileRegex))
				{
					Ruuvi_Temp TheValues[2];
					for (auto const& SortedLine : SortableFile)
					{
						TheValues[1] = Ruuvi_Temp(SortedLine);
						if (TheValues[1].IsValid())
						{
							if (TheValues[0].Time == TheValues[1].Time)
								TheValues[0] += TheValues[1];
							else
							{
								if (TheValues[0].IsValid())
									UpdateMRTGData(TheBlueToothAddress, TheValues[0], RuuviMRTGLogs);
								TheValues[0] = TheValues[1];
							}
						}
					}
					if (TheValues[0].IsValid())
						UpdateMRTGData(TheBlueToothAddress, TheValues[0], RuuviMRTGLogs);
				}
			}
		}
	}
}
// Finds log files specific to this program then reads the contents into the memory mapped structure simulating MRTG log files.
void ReadLoggedData(void)
{
	const std::regex LogFileRegex("(gvh|ruuvi)-[[:xdigit:]]{12}-[[:digit:]]{4}-[[:digit:]]{2}.txt");
	if (!LogDirectory.empty())
	{
		if (ConsoleVerbosity > 1)
			std::cout << "[" << getTimeISO8601(true) << "] ReadLoggedData: " << LogDirectory << std::endl;
		std::deque<std::filesystem::path> files;
		for (auto const& dir_entry : std::filesystem::directory_iterator{ LogDirectory })
			if (dir_entry.is_regular_file())
				if (std::regex_match(dir_entry.path().filename().string(), LogFileRegex))
					files.push_back(dir_entry);
		if (!files.empty())
		{
			sort(files.begin(), files.end());
			while (!files.empty())
			{
				ReadLoggedData(*files.begin());
				files.pop_front();
			}
		}
	}
}
void MonitorLoggedData(const int SecondsRecent = 35*60)
{
	if (!LogDirectory.empty())
	{
		for (auto it = GoveeMRTGLogs.begin(); it != GoveeMRTGLogs.end(); it++)
		{
			std::filesystem::path filename(GenerateLogFileName(it->first));
			struct stat64 FileStat({ 0 });
			if (0 == stat64(filename.c_str(), &FileStat))	// returns 0 if the file-status information is obtained
				if (!it->second.empty())
					if (FileStat.st_mtim.tv_sec > (it->second.begin()->Time + (SecondsRecent)))	// only read the file if it's at least thirty five minutes more recent than existing data
						ReadLoggedData(filename);
		}
	}
}
bool ReadTitleMap(const std::filesystem::path& TitleMapFilename)
{
	bool rval = false;
	static time_t LastModified = 0;
	struct stat64 TitleMapFileStat({ 0 });
	if (0 == stat64(TitleMapFilename.c_str(), &TitleMapFileStat))
	{
		rval = true;
		if (TitleMapFileStat.st_mtim.tv_sec > LastModified)	// only read the file if it's modified
		{
			std::ifstream TheFile(TitleMapFilename);
			if (TheFile.is_open())
			{
				LastModified = TitleMapFileStat.st_mtim.tv_sec;	// only update our time if the file is actually read
				if (ConsoleVerbosity > 0)
					std::cout << "[" << getTimeISO8601(true) << "] Reading: " << TitleMapFilename.string() << std::endl;
				else
					std::cerr << "Reading: " << TitleMapFilename.string() << std::endl;
				std::string TheLine;

				while (std::getline(TheFile, TheLine))
				{
					std::smatch BluetoothAddress;
					if (std::regex_search(TheLine, BluetoothAddress, BluetoothAddressRegex))
					{
						bdaddr_t TheBlueToothAddress(string2ba(BluetoothAddress.str()));
						const std::string delimiters(" \t");
						auto i = TheLine.find_first_of(delimiters);		// Find first delimiter
						i = TheLine.find_first_not_of(delimiters, i);	// Move past consecutive delimiters
						std::string theTitle = (i == std::string::npos) ? "" : TheLine.substr(i);
						AllBluetoothTitles.insert(std::make_pair(TheBlueToothAddress, theTitle));
					}
				}
				TheFile.close();
			}
		}
	}
	return(rval);
}
template <typename T> void WriteAllSVG(const std::map<bdaddr_t, std::vector<T>>& MRTGLogs)
{
	ReadTitleMap(SVGTitleMapFilename);
	for (auto const& [TheAddress, MRTG] : MRTGLogs)
	{
		if (!MRTG.empty())
		{
			std::string btAddress(ba2string(TheAddress));
			for (auto pos = btAddress.find(':'); pos != std::string::npos; pos = btAddress.find(':'))
				btAddress.erase(pos, 1);
			ThermometerType CacheThermometerType = MRTG.front().GetModel();
			if (CacheThermometerType == ThermometerType::Unknown)
			{
				auto foo = AllThermometers.find(TheAddress);
				if (foo != AllThermometers.end())
					CacheThermometerType = foo->second;
			}
			std::string ssTitle(btAddress + " " + ThermometerType2String(CacheThermometerType)); // default title
			if (AllBluetoothTitles.find(TheAddress) != AllBluetoothTitles.end())
				ssTitle = AllBluetoothTitles.find(TheAddress)->second;
			std::filesystem::path OutputPath;
			std::ostringstream OutputFilename;
			OutputFilename.str("");
			if (CacheThermometerType == ThermometerType::RUUVI)
				OutputFilename << "ruuvi-";
			else
				OutputFilename << "gvh-";
			OutputFilename << btAddress;
			OutputFilename << "-day.svg";
			OutputPath = SVGDirectory / OutputFilename.str();
			std::vector<T> TheValues;
			ReadMRTGData(MRTG, TheValues, GraphType::daily);
			WriteSVG(TheValues, OutputPath, ssTitle, GraphType::daily, SVGFahrenheit, SVGBattery & 0x01, SVGMinMax & 0x01);
			OutputFilename.str("");
			if (CacheThermometerType == ThermometerType::RUUVI)
				OutputFilename << "ruuvi-";
			else
				OutputFilename << "gvh-";
			OutputFilename << btAddress;
			OutputFilename << "-week.svg";
			OutputPath = SVGDirectory / OutputFilename.str();
			ReadMRTGData(MRTG, TheValues, GraphType::weekly);
			WriteSVG(TheValues, OutputPath, ssTitle, GraphType::weekly, SVGFahrenheit, SVGBattery & 0x02, SVGMinMax & 0x02);
			OutputFilename.str("");
			if (CacheThermometerType == ThermometerType::RUUVI)
				OutputFilename << "ruuvi-";
			else
				OutputFilename << "gvh-";
			OutputFilename << btAddress;
			OutputFilename << "-month.svg";
			OutputPath = SVGDirectory / OutputFilename.str();
			ReadMRTGData(MRTG, TheValues, GraphType::monthly);
			WriteSVG(TheValues, OutputPath, ssTitle, GraphType::monthly, SVGFahrenheit, SVGBattery & 0x04, SVGMinMax & 0x04);
			OutputFilename.str("");
			if (CacheThermometerType == ThermometerType::RUUVI)
				OutputFilename << "ruuvi-";
			else
				OutputFilename << "gvh-";
			OutputFilename << btAddress;
			OutputFilename << "-year.svg";
			OutputPath = SVGDirectory / OutputFilename.str();
			ReadMRTGData(MRTG, TheValues, GraphType::yearly);
			WriteSVG(TheValues, OutputPath, ssTitle, GraphType::yearly, SVGFahrenheit, SVGBattery & 0x08, SVGMinMax & 0x08);
		}
	}
}
void WriteSVGIndex(const std::filesystem::path LogDirectory, const std::filesystem::path SVGIndexFilename)
{
	const std::regex LogFileRegex("gvh-[[:xdigit:]]{12}-[[:digit:]]{4}-[[:digit:]]{2}.txt");
	if (!LogDirectory.empty())
	{
		if (ConsoleVerbosity > 0)
			std::cout << "[" << getTimeISO8601(true) << "] Reading: " << LogDirectory << std::endl;
		std::set<std::string> files;
		for (auto const& dir_entry : std::filesystem::directory_iterator{ LogDirectory })
			if (dir_entry.is_regular_file())
				if (std::regex_match(dir_entry.path().filename().string(), LogFileRegex))
					{
						const std::regex ModifiedBluetoothAddressRegex("[[:xdigit:]]{12}");
						std::smatch BluetoothAddressInFilename;
						std::string Stem(dir_entry.path().stem().string());
						if (std::regex_search(Stem, BluetoothAddressInFilename, ModifiedBluetoothAddressRegex))
							files.insert(BluetoothAddressInFilename.str());
					}
		if (!files.empty())
		{
			std::ofstream SVGIndexFile(SVGIndexFilename);
			if (SVGIndexFile.is_open())
			{
				if (ConsoleVerbosity > 0)
					std::cout << "[" << getTimeISO8601(true) << "] Writing: " << SVGIndexFilename << std::endl;
				SVGIndexFile << "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01 Transitional//EN\" \"http://www.w3.org/TR/html4/loose.dtd\">" << std::endl;
				SVGIndexFile << "<html>" << std::endl;
				SVGIndexFile << "<head>" << std::endl;
				SVGIndexFile << "\t<title>" << ProgramVersionString << "</title>" << std::endl;
				SVGIndexFile << "\t<meta http-equiv=\"content-type\" content=\"text/html; charset=iso-8859-15\">" << std::endl;
				SVGIndexFile << "\t<meta http-equiv=\"Refresh\" CONTENT=\"300\">" << std::endl;
				SVGIndexFile << "\t<meta http-equiv=\"Cache-Control\" content=\"no-cache\">" << std::endl;
				SVGIndexFile << "\t<meta http-equiv=\"Pragma\" CONTENT=\"no-cache\">" << std::endl;
				SVGIndexFile << "\t<style type=\"text/css\">" << std::endl;
				SVGIndexFile << "\t\tbody { color: black; }" << std::endl;
				SVGIndexFile << "\t\t.image { float: left; position: relative; zoom: 85%; }" << std::endl;
				SVGIndexFile << "\t\t@media only screen and (max-width: 980px) {" << std::endl;
				SVGIndexFile << "\t\t\t.image { float: left; position: relative; zoom: 190%; }" << std::endl;
				SVGIndexFile << "\t\t}" << std::endl;
				SVGIndexFile << "\t</style>" << std::endl;
				SVGIndexFile << "</head>" << std::endl;
				SVGIndexFile << "<body>" << std::endl;
				SVGIndexFile << "\t<div>" << std::endl;
				SVGIndexFile << std::endl;

				SVGIndexFile << "\t<div>" << std::endl;
				for (auto & ssBTAddress : files)
					SVGIndexFile << "\t<a href=\"#" << ssBTAddress << "\">" << ssBTAddress << "</a>" << std::endl;
				SVGIndexFile << "\t</div>" << std::endl;
				SVGIndexFile << std::endl;

				if (ConsoleVerbosity > 0)
					std::cout << "[" << getTimeISO8601(true) << "] Writing:";
				for (auto & ssBTAddress : files)
				{
					SVGIndexFile << "\t<div id=\"" << ssBTAddress << "\">" << std::endl; 
					SVGIndexFile << "\t<div class=\"image\"><img alt=\"" << ssBTAddress << "\" src=\"gvh-" << ssBTAddress << "-day.svg\" width=\"500\" height=\"135\"></div>" << std::endl;
					SVGIndexFile << "\t<div class=\"image\"><img alt=\"" << ssBTAddress << "\" src=\"gvh-" << ssBTAddress << "-week.svg\" width=\"500\" height=\"135\"></div>" << std::endl;
					SVGIndexFile << "\t<div class=\"image\"><img alt=\"" << ssBTAddress << "\" src=\"gvh-" << ssBTAddress << "-month.svg\" width=\"500\" height=\"135\"></div>" << std::endl;
					SVGIndexFile << "\t<div class=\"image\"><img alt=\"" << ssBTAddress << "\" src=\"gvh-" << ssBTAddress << "-year.svg\" width=\"500\" height=\"135\"></div>" << std::endl;
					SVGIndexFile << "\t</div>" << std::endl;
					SVGIndexFile << std::endl;
					if (ConsoleVerbosity > 0)
						std::cout << " " << ssBTAddress;
				}
				if (ConsoleVerbosity > 0)
					std::cout << std::endl;
				SVGIndexFile << "\t</div>" << std::endl;
				SVGIndexFile << "</body>" << std::endl;
				SVGIndexFile << "</html>" << std::endl;
				if (ConsoleVerbosity > 0)
					std::cout << "[" << getTimeISO8601(true) << "] Done" << std::endl;
			}
		}
	}
}
/////////////////////////////////////////////////////////////////////////////
// 2022-12-26 I finally found an example of using BlueTooth Low Energy (BTLE) GATT via the older sockets interface https://github.com/dlenski/ttblue
// I'll be heavily borrowing code from ttblue to see if I can't download historical data from the Govee Thermometers
// https://software-dl.ti.com/lprf/simplelink_cc2640r2_latest/docs/blestack/ble_user_guide/html/ble-stack-3.x/hci.html
// http://gbrault.github.io/gattclient/hci_8c.html#a8310688dd135cec47d8144c5b90da4fb
// https://novelbits.io/bluetooth-le-att-gatt-explained-connection-oriented-communication/
// https://epxx.co/artigos/bluetooth_gatt.html
// https://novelbits.io/design-bluetooth-low-energy-gatt-server-database/
#ifdef _BLUEZ_HCI_
const char* addr_type_name(const int dst_type)
{
	switch (dst_type)
	{
	case BDADDR_BREDR: return "BDADDR_BREDR";
	case BDADDR_LE_PUBLIC: return "BDADDR_LE_PUBLIC";
	case BDADDR_LE_RANDOM: return "BDADDR_LE_RANDOM";
	default: return NULL;
	}
}
#define ATT_CID 4
typedef struct __attribute__((__packed__)) { uint8_t opcode; uint16_t starting_handle; uint16_t ending_handle; uint16_t UUID; } GATT_DeclarationPacket;
typedef struct __attribute__((__packed__)) { uint8_t opcode; uint16_t handle; uint8_t buf[20]; } GATT_DataPacket;
typedef struct __attribute__((__packed__)) { uint8_t opcode; uint16_t handle; } GATT_ReadPacket;
class BlueToothServiceCharacteristic { public: uint16_t starting_handle; uint8_t properties; uint16_t ending_handle; bt_uuid_t theUUID; };
class BlueToothService { public: bt_uuid_t theUUID; uint16_t starting_handle; uint16_t ending_handle; std::vector<BlueToothServiceCharacteristic> characteristics; };
const int bt_TimeOut = 1000;
bool operator ==(const bt_uuid_t& a, const bt_uuid_t& b)
{
	if (a.type != b.type)
		return(false);
	else
		switch (a.type)
		{
		case 16:
			return (a.value.u16 == b.value.u16);
		case 32:
			return (a.value.u32 == b.value.u32);
		case 128:
		default:
			if (a.value.u128.data[0] != b.value.u128.data[0])
				return (false);
			if (a.value.u128.data[1] != b.value.u128.data[1])
				return (false);
			if (a.value.u128.data[2] != b.value.u128.data[2])
				return (false);
			if (a.value.u128.data[3] != b.value.u128.data[3])
				return (false);
			if (a.value.u128.data[4] != b.value.u128.data[4])
				return (false);
			if (a.value.u128.data[5] != b.value.u128.data[5])
				return (false);
			if (a.value.u128.data[6] != b.value.u128.data[6])
				return (false);
			if (a.value.u128.data[7] != b.value.u128.data[7])
				return (false);
			if (a.value.u128.data[8] != b.value.u128.data[8])
				return (false);
			if (a.value.u128.data[9] != b.value.u128.data[9])
				return (false);
			if (a.value.u128.data[10] != b.value.u128.data[10])
				return (false);
			if (a.value.u128.data[11] != b.value.u128.data[11])
				return (false);
			if (a.value.u128.data[12] != b.value.u128.data[12])
				return (false);
			if (a.value.u128.data[13] != b.value.u128.data[13])
				return (false);
			if (a.value.u128.data[14] != b.value.u128.data[14])
				return (false);
			if (a.value.u128.data[15] != b.value.u128.data[15])
				return (false);
			return (true);
		}
	return(false);
}
std::string bt_UUID_2_String(const bt_uuid_t* uuid)
{
	char local[37] = { 0 };
	bt_uuid_to_string(uuid, local, sizeof(local));
	std::string rVal(local);
	if (uuid->type == uuid->BT_UUID16)
	{
		std::stringstream ss;
		ss << std::hex << std::setw(4) << std::setfill('0') << uuid->value.u16;
		switch (uuid->value.u16)
		{
			// These 16 bit UUIDs were retrieved from 3.8.2 Characteristics by UUID
			// https://www.bluetooth.com/specifications/assigned-numbers/ 
		case 0x1800:
			ss << " (Generic Access)";
			break;
		case 0x1801:
			ss << " (Generic Attribute)";
			break;
		case 0x180A:
			ss << " (Device Information)";
			break;
		case 0xFEF5:
			ss << " (Dialog Semiconductor GmbH)";
			break;
		case 0x2A00:
			ss << " (Device Name)";
			break;
		case 0x2A01:
			ss << " (Appearance)";
			break;
		case 0x2A04:
			ss << " (Peripheral Preferred Connection Parameters)";
			break;
		case 0x2A05:
			ss << " (Service Changed)";
			break;
		case 0x2A27:
			ss << " (Hardware Revision String)";
			break;
		case 0x2A29:
			ss << " (Manufacturer Name String)";
			break;
		case 0x2A24:
			ss << " (Model Number String)";
			break;
		case 0x2A26:
			ss << " (Firmware Revision String)";
			break;
		case 0x2A28:
			ss << " (Software Revision String)";
			break;
		case 0x2A23:
			ss << " (System ID)";
			break;
		case 0x2A50:
			ss << " (PnP ID)";
			break;
		case 0x2AA6:
			ss << " (Central Address Resolution)";
			break;
		case 0x2AC9:
			ss << " (Resolvable Private Address Only)";
			break;
		case 0x2901:
			ss << " (Characteristic User Description)";
			break;
		case 0x2902:
			ss << " (Client Characteristic Configuration)";
		}
		rVal = ss.str();
	}
	return(rVal);
}
/////////////////////////////////////////////////////////////////////////////
std::string iBeacon(const uint16_t Manufacturer, const std::vector<uint8_t>& Data) // const uint8_t* const data)
{
	std::ostringstream ssValue;
	{
		if (Manufacturer == 0x0006)
		{
			ssValue << " (Microsoft)";
			// https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-cdp/77b446d0-8cea-4821-ad21-fabdf4d9a569
			// Microsoft Advertising Beacon
			// if (data_len == 0x1E) // Set to 30 (0x1E)	
			if (Data[0] == 0x01) // Scenario_Type
				ssValue << " (Bluetooth)";
			ssValue << " (Version) " << int(Data[1] >> 5);
			int Device_Type = Data[1] & 0x1F;
			switch (Device_Type)
			{
			case 1:
				ssValue << " (Xbox One)";
				break;
			case 6:
				ssValue << " (Apple iPhone)";
				break;
			case 7:
				ssValue << " (Apple iPad)";
				break;
			case 8:
				ssValue << " (Android device)";
				break;
			case 9:
				ssValue << " (Windows 10 Desktop)";
				break;
			case 11:
				ssValue << " (Windows 10 Phone)";
				break;
			case 12:
				ssValue << " (Linux device)";
				break;
			case 13:
				ssValue << " (Windows IoT)";
				break;
			case 14:
				ssValue << " (Surface Hub)";
				break;
			case 15:
				ssValue << " (Windows laptop)";
				break;
			case 16:
				ssValue << " (Windows tablet)";
				break;
			default:
				ssValue << " (?) " << Device_Type;
			}
		}
		else if (Manufacturer == 0x004c)
		{
			ssValue << " (Apple)";
			if (Data.size() >= 23)
			{
				if ((Data[0] == 0x02) && (Data[1] == 0x15)) // SubType: 0x02 (iBeacon) && SubType Length: 0x15
				{
					// 2 3  4  5  6 7 8 9 0 1 2 3 4 5 6 7 8 9 0  1 2  3 4  5
					// 4C00 02 15 494E54454C4C495F524F434B535F48 5750 740F 5CC2
					// 4C00 02 15494E54454C4C495F524F434B535F48 5750 75F2 FFC2
					// Apple Company Code: 0x004C
					// UUID 16 bytes
					// Major 2 bytes
					// Minor 2 bytes
					ssValue << " (iBeacon)";
					uint128_t UUID_data({ Data[2], Data[3], Data[4], Data[5], Data[6], Data[7], Data[8], Data[9], Data[10], Data[11], Data[12], Data[13], Data[14], Data[15], Data[16], Data[17] });
					bt_uuid_t theUUID;
					bt_uuid128_create(&theUUID, UUID_data);
					ssValue << " (UUID) " << bt_UUID_2_String(&theUUID);
					ssValue << " (Major) ";
					ssValue << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(Data[18]);
					ssValue << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(Data[19]);
					ssValue << " (Minor) ";
					ssValue << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(Data[20]);
					ssValue << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(Data[21]);
					ssValue << " (RSSI) ";
					ssValue << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(Data[22]);
					// https://en.wikipedia.org/wiki/IBeacon
					// https://scapy.readthedocs.io/en/latest/layers/bluetooth.html#apple-ibeacon-broadcast-frames
					// https://atadiat.com/en/e-bluetooth-low-energy-ble-101-tutorial-intensive-introduction/
					// https://deepai.org/publication/handoff-all-your-privacy-a-review-of-apple-s-bluetooth-low-energy-continuity-protocol
				}
			}
		}
		else if (Manufacturer == 0x02e1)
			ssValue << " (Victron Energy BV)";
	}
	return(ssValue.str());
}
// My command to stop and start bluetooth scanning
int bt_LEScan(int BlueToothDevice_Handle, const bool enable, const std::set<bdaddr_t>& BT_WhiteList, const bool HCI_Passive_Scanning)
{
	uint8_t bt_ScanType(0x01);		// Scan Type: Active (0x01)
	// In passive scanning, the BLE module just listens to other node advertisements.
	// in active scanning the module will request more information once an advertisement is received, and the advertiser will answer with information like friendly name and supported profiles.
	if (HCI_Passive_Scanning)
		bt_ScanType = 0x00;
	// For a long time my code set bt_ScanInterval(0x0012) bt_ScanWindow(0x0012) followed by bt_ScanInterval(0x1f40) bt_ScanWindow(0x1f40)
	//const uint16_t bt_ScanInterval(18);	// Scan Interval: 18 (11.25 msec) (how long to wait between scans).
	//const uint16_t bt_ScanWindow(18);	// Scan Window: 18 (11.25 msec) (how long to scan)
	//const uint16_t bt_ScanInterval(8000);	// Scan Interval: 8000 (5000 msec) (how long to wait between scans).
	//const uint16_t bt_ScanWindow(800);	// Scan Window: 800 (500 msec) (how long to scan)
	//const uint16_t bt_ScanInterval(96);	// Scan Interval: 96 (60 msec) (how long to wait between scans).
	//const uint16_t bt_ScanWindow(48);	// Scan Window: 48 (30 msec) (how long to scan)
	// Interval and Window are in steps of 0.625ms
	// Apple's foreground mode of 30 ms scanWindow with 40 ms scanInterval means that for a base
	// advertising interval of 1022.5 ms that you see the device within 1 second about 3/4ths of
	// the time and always within 2 seconds, assuming no RF interference obscuring the advertising
	// packet. In background mode with a 30 ms scanWindow and 300 ms scanInterval, the median time
	// becomes 5 seconds and the usual maximum becomes 19 seconds though with very bad luck of the
	// random shifts it could be a little longer.
	//const uint16_t bt_ScanInterval(64);	// Scan Interval: 64 (40 msec) (how long to wait between scans).
	//const uint16_t bt_ScanWindow(48);	// Scan Window: 48 (30 msec) (how long to scan)
	// 2023-10-08 I'm still having problems recieving data from many of my h5074 devices, so am trying a set of scan parameters that I'll cycle through each time I enable scanning
	static std::vector<std::pair<uint16_t, uint16_t>> ScanParameterList;	// Pair corresponding to ScanInterval and ScanWindow
	if (ScanParameterList.empty())
	{
		ScanParameterList.push_back(std::make_pair(64, 48));	// ScanInterval = 64 (40 msec) ScanWindow = 48 (30 msec) (how long to scan) (Apple Reccommended)
		ScanParameterList.push_back(std::make_pair(96, 48));	// ScanInterval = 96 (60 msec) ScanWindow = 48 (30 msec) (how long to scan)
		ScanParameterList.push_back(std::make_pair(18, 18));	// ScanInterval = Scanwindow = 18 (11.25 msec) (how long to scan)
		//ScanParameterList.push_back(std::make_pair(8000, 800)); // ScanInterval = 8000 (5000 msec) ScanWindow = 800 (500 msec) (how long to scan)
		//ScanParameterList.push_back(std::make_pair(8000, 8000));// ScanInterval = 8000 (5000 msec) ScanWindow = 8000 (5000 msec) (how long to scan)
		//ScanParameterList.push_back(std::make_pair(8000, 3200));// ScanInterval = 8000 (5000 msec) ScanWindow = 3200 (2000 msec) (how long to scan)
	}
	const uint8_t bt_ScanFilterDuplicates(0x00);	// Set this once, to make sure I'm consistent through the file.
	// https://development.libelium.com/ble-networking-guide/scanning-ble-devices
	// https://electronics.stackexchange.com/questions/82098/ble-scan-interval-and-window
	// https://par.nsf.gov/servlets/purl/10275622
	// https://e2e.ti.com/support/wireless-connectivity/bluetooth-group/bluetooth/f/bluetooth-forum/616269/cc2640r2f-q1-how-scan-interval-window-work-during-scanning-duration
	// https://www.scirp.org/journal/paperinformation.aspx?paperid=106311
	// https://microchipdeveloper.com/wireless:ble-link-layer-discovery has a nice description of Passive Scanning vs Active Scanning
	int btRVal = 0;
	uint8_t bt_ScanFilterPolicy = 0x00; // Scan Filter Policy: Accept all advertisements, except directed advertisements not addressed to this device (0x00)
	if (enable)
	{
		time_t TimeNow;
		time(&TimeNow);
		static auto ScanParameters = ScanParameterList.begin();
		auto bt_ScanInterval(ScanParameters->first);
		auto bt_ScanWindow(ScanParameters->second);

		static time_t LastScanEnableMessage = TimeNow;
		bt_LEScan(BlueToothDevice_Handle, false, BT_WhiteList, HCI_Passive_Scanning); // call this routine recursively to disable any existing scanning
		if (!BT_WhiteList.empty())
		{
			const bdaddr_t TestAddress = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff }; // BDADDR_ALL;
			if (TestAddress == *BT_WhiteList.begin()) // if first element in whitelist is FF:FF:FF:FF:FF:FF
			{
				if (ConsoleVerbosity > 0)
					std::cout << "[" << getTimeISO8601(true) << "] BlueTooth Address Filter:";
				else
					if (difftime(TimeNow, LastScanEnableMessage) > (60 * 5)) // Reduce Spamming Syslog
						std::cerr << "BlueTooth Address Filter:";
				for (auto& iter : AllThermometers)
				{
					const bdaddr_t FilterAddress(iter.first);
					bool bRandomAddress = (FilterAddress.b[5] >> 4 == 0xC || FilterAddress.b[5] >> 4 == 0xD); // If the two most significant bits of the address are set to 1, it is defined as a Random Static Address
					hci_le_add_white_list(BlueToothDevice_Handle, &FilterAddress, (bRandomAddress ? LE_RANDOM_ADDRESS : LE_PUBLIC_ADDRESS), bt_TimeOut);
					if (ConsoleVerbosity > 0)
						std::cout << " [" << ba2string(FilterAddress) << "]";
					else
						if (difftime(TimeNow, LastScanEnableMessage) > (60 * 5)) // Reduce Spamming Syslog
							std::cerr << " [" << ba2string(FilterAddress) << "]";
				}
				if (ConsoleVerbosity > 0)
					std::cout << std::endl;
				else
					if (difftime(TimeNow, LastScanEnableMessage) > (60 * 5)) // Reduce Spamming Syslog
						std::cerr << std::endl;
			}
			else
			{
				if (ConsoleVerbosity > 1)
					std::cout << "[" << getTimeISO8601(true) << "] BlueTooth Address Filter:";
				for (auto& iter : BT_WhiteList)
				{
					const bdaddr_t FilterAddress(iter);
					bool bRandomAddress = (FilterAddress.b[5] >> 4 == 0xC || FilterAddress.b[5] >> 4 == 0xD); // If the two most significant bits of the address are set to 1, it is defined as a Random Static Address
					hci_le_add_white_list(BlueToothDevice_Handle, &FilterAddress, (bRandomAddress ? LE_RANDOM_ADDRESS : LE_PUBLIC_ADDRESS), bt_TimeOut);
					if (ConsoleVerbosity > 1)
						std::cout << " [" << ba2string(FilterAddress) << "]";
				}
				if (ConsoleVerbosity > 1)
					std::cout << std::endl;
			}
			bt_ScanFilterPolicy = 0x01; // Scan Filter Policy: Accept only advertisements from devices in the White List. Ignore directed advertisements not addressed to this device (0x01)
		}
		btRVal = hci_le_set_scan_parameters(BlueToothDevice_Handle, bt_ScanType, htobs(bt_ScanInterval), htobs(bt_ScanWindow), LE_RANDOM_ADDRESS, bt_ScanFilterPolicy, bt_TimeOut);
		// It's been reported that on Linux version 5.19.0-28-generic (x86_64) the bluetooth scanning produces an error,
		// This custom code setting extended scan parameters is an attempt to work around the issue (2023-02-06)
		if (btRVal < 0)
			// If the standard scan parameters commands fails, try the extended command.
			btRVal = hci_le_set_ext_scan_parameters(BlueToothDevice_Handle, bt_ScanType, htobs(bt_ScanInterval), htobs(bt_ScanWindow), LE_RANDOM_ADDRESS, bt_ScanFilterPolicy, bt_TimeOut);
		if (btRVal < 0)
			std::cerr << "[                   ] " << ConsoleRed << "Error: Failed to set scan parameters: " << strerror(errno) << ConsoleReset << std::endl;
		else
		{
			btRVal = hci_le_set_scan_enable(BlueToothDevice_Handle, 0x01, bt_ScanFilterDuplicates, bt_TimeOut);
			if (btRVal < 0)
				// If the standard scan enable commands fails, try the extended command.
				btRVal = hci_le_set_ext_scan_enable(BlueToothDevice_Handle, 0x01, bt_ScanFilterDuplicates, bt_TimeOut);
			if (btRVal < 0)
			{
				std::cerr << "[                   ] " << ConsoleRed << "Error: Failed to enable scan: " << strerror(errno) << " (" << errno << ")" << ConsoleReset << std::endl;
				if (errno == EPERM)
				{
					std::cerr << "**********************************************************" << std::endl;
					std::cerr << " NOTE: This program lacks the permissions necessary for" << std::endl;
					std::cerr << "  manipulating the raw Bluetooth HCI socket, which" << std::endl;
					std::cerr << "  is required for scanning and for setting the minimum" << std::endl;
					std::cerr << "  connection inverval to speed up data transfer.\n" << std::endl << std::endl;
					std::cerr << "  To fix this, run it as root or, better yet, set the" << std::endl;
					std::cerr << "  following capabilities on the GoveeBTTempLogger executable:\n" << std::endl << std::endl;
					std::cerr << "  # sudo setcap 'cap_net_raw,cap_net_admin+eip' goveebttemplogger\n" << std::endl << std::endl;
					std::cerr << "**********************************************************" << std::endl;
				}
			}
			else
			{
				if (ConsoleVerbosity > 0)
					std::cout << "[" << getTimeISO8601(true) << "] Scanning Started. ScanInterval(" << double(bt_ScanInterval) * 0.625 << " msec) ScanWindow(" << double(bt_ScanWindow) * 0.625 << " msec) ScanType(" << uint(bt_ScanType) << ")" << std::endl;
				else
				{
					if (difftime(TimeNow, LastScanEnableMessage) > (60 * 5)) // Reduce Spamming Syslog
					{
						LastScanEnableMessage = TimeNow;
						std::cerr << ProgramVersionString << " (listening for Bluetooth Low Energy Advertisements) ScanInterval(" << double(bt_ScanInterval) * 0.625 << " msec) ScanWindow(" << double(bt_ScanWindow) * 0.625 << " msec) ScanType(" << uint(bt_ScanType) << ")" << std::endl;
					}
				}
			}
		}
		if (++ScanParameters == ScanParameterList.end())
			ScanParameters = ScanParameterList.begin();
	}
	else
	{
		btRVal = hci_le_set_scan_enable(BlueToothDevice_Handle, 0x00, bt_ScanFilterDuplicates, bt_TimeOut);
		if (btRVal < 0)
			// If the standard scan enable commands fails, try the extended command.
			btRVal = hci_le_set_ext_scan_enable(BlueToothDevice_Handle, 0x00, bt_ScanFilterDuplicates, bt_TimeOut);
		if (!BT_WhiteList.empty())
		{
			hci_le_clear_white_list(BlueToothDevice_Handle, bt_TimeOut);
			bt_ScanFilterPolicy = 0x00; // Scan Filter Policy: Accept all advertisements, except directed advertisements not addressed to this device (0x00)
		}
		//if (hci_le_set_scan_parameters(BlueToothDevice_Handle, bt_ScanType, htobs(18), htobs(18), LE_RANDOM_ADDRESS, bt_ScanFilterPolicy, bt_TimeOut) < 0)
		//	hci_le_set_ext_scan_parameters(BlueToothDevice_Handle, bt_ScanType, htobs(18), htobs(18), LE_RANDOM_ADDRESS, bt_ScanFilterPolicy, bt_TimeOut);
		if (ConsoleVerbosity > 0)
			std::cout << "[" << getTimeISO8601(true) << "] Scanning Stopped." << std::endl;
	}
	return(btRVal);
}
/////////////////////////////////////////////////////////////////////////////
void bt_ListDevices(void)
{
	// https://www.linumiz.com/bluetooth-list-available-controllers/
	// I used the blog post above to learn develop an HCI routine to list the bluetooth devices

	std::ostringstream ssOutput;
	std::vector<struct hci_dev_info> hci_devices;
	for (auto i = 0; i < HCI_MAX_DEV; i++)
	{
		struct hci_dev_info hci_device_info;
		if (hci_devinfo(i, &hci_device_info) == 0)
			hci_devices.push_back(hci_device_info);
	}
	for (auto& hci_device : hci_devices)
	{
		if (hci_test_bit(HCI_UP, &hci_device.flags))
		{
			if (ConsoleVerbosity > 0)
				ssOutput << "[                   ] ";
			ssOutput << "Host Controller Address: " << ba2string(hci_device.bdaddr) << " BlueTooth Device ID: " << hci_device.dev_id << " HCI Name: " << hci_device.name << std::endl;
		}
	}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
}
unsigned char BlueZ_HCI_GATT_EnableNotification(const bdaddr_t& TheBTAddress, const uint16_t handle, int l2cap_socket)
{
	unsigned char buf[HCI_MAX_EVENT_SIZE] = { 0 };
	struct __attribute__((__packed__)) { uint8_t opcode; uint16_t handle; uint8_t buf[2]; } pkt = { BT_ATT_OP_WRITE_REQ, handle,{ 0x01 ,0x00 } };
	pkt.handle++;
	if (ConsoleVerbosity > 1)
	{
		std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] ==> BT_ATT_OP_WRITE_REQ Handle: ";
		std::cout << std::hex << std::setfill('0') << std::setw(4) << pkt.handle << " Value: ";
		for (auto& iterator : pkt.buf)
			std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
		std::cout << " (EnableNotification)" << std::endl;
	}
	if (-1 == send(l2cap_socket, &pkt, sizeof(pkt), 0))
		buf[0] = BT_ATT_OP_ERROR_RSP;
	else
	{
		auto bufDataLen = recv(l2cap_socket, buf, sizeof(buf), 0);
		if (-1 == bufDataLen)
			buf[0] = BT_ATT_OP_ERROR_RSP;
		else
		{
			if (buf[0] == BT_ATT_OP_WRITE_RSP)
			{
				if (ConsoleVerbosity > 1)
					std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_WRITE_RSP" << std::endl;
			}
			else if (buf[0] == BT_ATT_OP_ERROR_RSP)
			{
				struct __attribute__((__packed__)) bt_error { uint8_t opcode; uint8_t req_opcode; uint16_t handle; uint8_t errcode; } *result = (bt_error*)&(buf[0]);
				if (ConsoleVerbosity > 1)
				{
					std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_ERROR_RSP";
					std::cout << " Handle: " << std::hex << std::setw(4) << std::setfill('0') << result->handle;
					std::cout << " Error: " << std::dec << result->errcode;
					std::cout << std::endl;
				}
				buf[0] = 0; // this allows me to keep looping
			}
		}
	}
	return buf[0];
}
/////////////////////////////////////////////////////////////////////////////
std::array<uint8_t, 20> encrypt_packet(const std::array<uint8_t, 20>& plaintext, const std::array<uint8_t, 16>& key)
{
	std::array<uint8_t, 20> ciphertext;
	if (key != std::array<uint8_t, 16>{0})
	{
		std::array<uint8_t, 16> aes_part;
		std::array<uint8_t, 4> rc4_part;

		EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
		if (EVP_EncryptInit_ex(ctx, EVP_aes_128_ecb(), nullptr, key.data(), nullptr) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_EncryptInit_ex EVP_aes_128_ecb() failed");
		}
		EVP_CIPHER_CTX_set_padding(ctx, 0);
		int out_len1 = 0;
		if (EVP_EncryptUpdate(ctx, aes_part.data(), &out_len1, plaintext.data(), 16) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_EncryptUpdate aes_part failed");
		}
		int out_len2 = 0;
		if (EVP_EncryptFinal_ex(ctx, aes_part.data() + out_len1, &out_len2) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_EncryptFinal_ex aes_part failed");
		}
		EVP_CIPHER_CTX_reset(ctx);
		if (EVP_EncryptInit_ex(ctx, EVP_rc4(), nullptr, key.data(), nullptr) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_EncryptInit_ex EVP_rc4() failed");
		}
		out_len1 = 0;
		if (EVP_EncryptUpdate(ctx, rc4_part.data(), &out_len1, plaintext.data()+16, 4) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_EncryptUpdate rc4_part failed");
		}
		out_len2 = 0;
		if (EVP_EncryptFinal_ex(ctx, rc4_part.data() + out_len1, &out_len2) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_EncryptFinal_ex rc4_part failed");
		}
		EVP_CIPHER_CTX_free(ctx);

		for (auto index = 0; index < 16; index++)
			ciphertext[index] = aes_part[index];
		for (auto index = 0; index < 4; index++)
			ciphertext[16 + index] = rc4_part[index];
	}
	else
		ciphertext = plaintext;
	return(ciphertext);
}
std::array<uint8_t, 20> decrypt_packet(const std::array<uint8_t, 20>& ciphertext, const std::array<uint8_t, 16>& key)
{
	std::array<uint8_t, 20> plaintext;
	if (key != std::array<uint8_t, 16>{0})
	{
		std::array<uint8_t, 16> aes_part;
		std::array<uint8_t, 4> rc4_part;

		EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
		if (EVP_DecryptInit_ex(ctx, EVP_aes_128_ecb(), nullptr, key.data(), nullptr) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_DecryptInit_ex EVP_aes_128_ecb() failed");
		}
		EVP_CIPHER_CTX_set_padding(ctx, 0);
		int out_len1 = 0;
		if (EVP_DecryptUpdate(ctx, aes_part.data(), &out_len1, ciphertext.data(), 16) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_DecryptUpdate aes_part failed");
		}
		int out_len2 = 0;
		if (EVP_DecryptFinal_ex(ctx, aes_part.data() + out_len1, &out_len2) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_DecryptFinal_ex aes_part failed");
		}
		EVP_CIPHER_CTX_reset(ctx);
		if (EVP_EncryptInit_ex(ctx, EVP_rc4(), nullptr, key.data(), nullptr) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_EncryptInit_ex EVP_rc4() failed");
		}
		out_len1 = 0;
		if (EVP_EncryptUpdate(ctx, rc4_part.data(), &out_len1, ciphertext.data() + 16, 4) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_EncryptUpdate rc4_part failed");
		}
		out_len2 = 0;
		if (EVP_EncryptFinal_ex(ctx, rc4_part.data() + out_len1, &out_len2) != 1)
		{
			EVP_CIPHER_CTX_free(ctx);
			throw std::runtime_error("EVP_EncryptFinal_ex rc4_part failed");
		}
		EVP_CIPHER_CTX_free(ctx);

		for (auto index = 0; index < 16; index++)
			plaintext[index] = aes_part[index];
		for (auto index = 0; index < 4; index++)
			plaintext[16 + index] = rc4_part[index];
	}
	else 
		plaintext = ciphertext;
	return(plaintext);
}
void GATT_DataPacketEncrypt(const std::array<uint8_t, 16>& session_key, GATT_DataPacket& packet)
{
	// Create a checksum in the last byte by XOR each of the buffer bytes.
	packet.buf[(sizeof(packet.buf) / sizeof(packet.buf[0])) - 1] = 0;
	for (auto index = std::size_t(0); index < sizeof(packet.buf) / sizeof(packet.buf[0]) - 1; index++)
		packet.buf[(sizeof(packet.buf) / sizeof(packet.buf[0])) - 1] ^= packet.buf[index];
	if (session_key != std::array<uint8_t, 16>{0})
	{
		std::array<uint8_t, 20> plaintext{ packet.buf[0], packet.buf[1], packet.buf[2], packet.buf[3], packet.buf[4], packet.buf[5], packet.buf[6], packet.buf[7], packet.buf[8], packet.buf[9], packet.buf[10], packet.buf[11], packet.buf[12], packet.buf[13], packet.buf[14], packet.buf[15], packet.buf[16], packet.buf[17], packet.buf[18], packet.buf[19] };
		auto ciphertext = encrypt_packet(plaintext, session_key);
		for (auto index = 0; index < sizeof(packet.buf) / sizeof(packet.buf[0]); index++)
			packet.buf[index] = ciphertext[index];
	}
}
void GATT_DataPacketDecrypt(const std::array<uint8_t, 16>& session_key, GATT_DataPacket& packet)
{
	if (session_key != std::array<uint8_t, 16>{0})
	{
		std::array<uint8_t, 20> ciphertext;
		for (auto index = 0; index < sizeof(packet.buf) / sizeof(packet.buf[0]); index++)
			ciphertext[index] = packet.buf[index];
		auto plaintext = decrypt_packet(ciphertext, session_key);
		for (auto index = 0; index < sizeof(packet.buf) / sizeof(packet.buf[0]); index++)
			packet.buf[index] = plaintext[index];
	}
}
const std::array<uint8_t, 16> PreSharedKey{ 0x4d, 0x61, 0x6b, 0x69, 0x6e, 0x67, 0x4c, 0x69, 0x66, 0x65, 0x53, 0x6d, 0x61, 0x72, 0x74, 0x65 }; // The Govee Home app contains a hardcoded 16-byte PSK: "MakingLifeSmarte"
/////////////////////////////////////////////////////////////////////////////
// Connect to a Thermometer device over Bluetooth and download its historical data.
template <typename T> time_t BlueZ_HCI_ConnectAndDownload(int BlueToothDevice_Handle, T & TheDevice)
{
	const bdaddr_t TheBTAddress(TheDevice.GetMACAddress());
	if (ConsoleVerbosity > 2)
		std::cout << "[                   ] " << __func__ << " " << ba2string(TheBTAddress) << std::endl;
	time_t TimeDownloadStart(0);
	if (TheDevice.GetConnectable())
	{
	uint16_t DataPointsRecieved(0);
	uint16_t offset(0);
	const auto ConnectedThermometerType = TheDevice.GetModel();
	// Disable scanning before connecting to the device
	auto ScanDisableResult = hci_le_set_scan_enable(BlueToothDevice_Handle, 0x00, 0x00, bt_TimeOut);
	if (ScanDisableResult < 0)
		// If the standard scan enable commands fails, try the extended command.
		ScanDisableResult = hci_le_set_ext_scan_enable(BlueToothDevice_Handle, 0x00, 0x00, bt_TimeOut);
	if (ScanDisableResult < 0)
	{
		if (ConsoleVerbosity > 0)
			std::cerr << "[                   ] " << ConsoleRed << "Error: Failed to disable scan: " << strerror(errno) << " (" << errno << ")" << ConsoleReset << std::endl;
	}
	else
	{
		// Save the current HCI filter (Host Controller Interface)
		struct hci_filter original_filter;
		socklen_t olen = sizeof(original_filter);
		if (0 == getsockopt(BlueToothDevice_Handle, SOL_HCI, HCI_FILTER, &original_filter, &olen))
		{
			// Bluetooth HCI Command - LE Create Connection (BD_ADDR: e3:5e:cc:21:5c:0f (e3:5e:cc:21:5c:0f))
			uint16_t handle = 0;
			//bool bRandomAddress = (TheBTAddress.b[5] >> 4 == 0xC || TheBTAddress.b[5] >> 4 == 0xD); // If the two most significant bits of the address are set to 1, it is defined as a Random Static Address
			bool bRandomAddress = TheDevice.GetBDAddrType() == LE_RANDOM_ADDRESS;
			auto CreateConnectionResult = hci_le_create_conn(
				BlueToothDevice_Handle,
				96, // interval, Scan Interval: 96 (60 msec)
				48, // window, Scan Window: 48 (30 msec)
				0x00, // initiator_filter, Initiator Filter Policy: Use Peer Address (0x00)
				(bRandomAddress ? LE_RANDOM_ADDRESS : LE_PUBLIC_ADDRESS), // peer_bdaddr_type, Peer Address Type: Public Device Address (0x00)
				//TheDevice.GetBDAddrType(), // peer_bdaddr_type, Peer Address Type: Public Device Address (0x00)
				TheBTAddress, // BD_ADDR: e3:5e:cc:21:5c:0f (e3:5e:cc:21:5c:0f)
				LE_RANDOM_ADDRESS, // own_bdaddr_type, Own Address Type: Random Device Address (0x01)
				24, // min_interval, Connection Interval Min: 24 (30 msec)
				40, // max_interval, Connection Interval Max: 40 (50 msec)
				0, // latency, Connection Latency: 0 (number events)
				2000, // supervision_timeout, Supervision Timeout: 2000 (20 sec)
				0, // min_ce_length, Min CE Length: 0 (0 msec)
				0, // max_ce_length, Max CE Length: 0 (0 msec)
				&handle,
				10000);	// A 10 second timeout gives me a chance of success
			if (ConsoleVerbosity > 1)
			{
				std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] hci_le_create_conn Return(" << std::dec << CreateConnectionResult << ") handle (" << std::hex << std::setw(4) << std::setfill('0') << handle << ")";
				if (CreateConnectionResult != 0)
					std::cout << ConsoleRed << " Failed to create connection: " << strerror(errno) << " (" << errno << ")" << ConsoleReset;
				std::cout << std::endl;
			}
			if (CreateConnectionResult == 0)
			{
				// Set the HCI filter to receive only events related to the connection handle
				struct hci_filter new_filter;
				hci_filter_clear(&new_filter);
				hci_filter_set_ptype(HCI_EVENT_PKT, &new_filter);
				hci_filter_set_event(EVT_LE_META_EVENT, &new_filter);
				hci_filter_set_event(EVT_DISCONN_COMPLETE, &new_filter);
				if (setsockopt(BlueToothDevice_Handle, SOL_HCI, HCI_FILTER, &new_filter, sizeof(new_filter)) < 0)
				{
					if (ConsoleVerbosity > 1)
						std::cerr << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] Failed to set HCI filter: " << strerror(errno) << " (" << errno << ")" << std::endl;
				}
			}

#ifdef BT_READ_REMOTE_FEATURES
			if ((iRet == 0) && (handle != 0))
			{
				// Bluetooth HCI Command - LE Read Remote Features
				uint8_t features[8];
				if (hci_le_read_remote_features(BlueToothDevice_Handle, handle, features, 15000) != -1)
				{
					char* cp = lmp_featurestostr(features, "", 50);
					if (cp != NULL)
					{
						std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "]     Features: " << cp << std::endl;
						bt_free(cp);
					}
				}
			}
#endif
#ifdef BT_READ_REMOTE_VERSION
			if ((iRet == 0) && (handle != 0))
			{
				// Bluetooth HCI Command - Read Remote Version Information
				struct hci_version ver;
				iRet = hci_read_remote_version(BlueToothDevice_Handle, handle, &ver, 15000);
				if (iRet != -1)
				{
					std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "]      Version: " << lmp_vertostr(ver.lmp_ver) << std::endl;
					std::cout << "[-------------------] [" << ba2string(TheBTAddress) << "]   Subversion: " << std::hex << std::setw(2) << std::setfill('0') << ver.lmp_subver << std::endl;
					std::cout << "[-------------------] [" << ba2string(TheBTAddress) << "] Manufacturer: " << bt_compidtostr(ver.manufacturer) << std::endl;
				}
			}
#endif
#ifdef BT_CONN_UPDATE
			if ((iRet == 0) && (handle != 0))
			{
				iRet = hci_le_conn_update(
					BlueToothDevice_Handle,
					handle,
					6,		//Connection Interval Min : 6 (7.5 msec)
					6,		//Connection Interval Max : 6 (7.5 msec)
					0,		//Connection Latency : 0 (number events)
					2000,	//Supervision Timeout : 2000 (20 sec)
					bt_TimeOut);
			}
#endif
			if ((CreateConnectionResult == 0) && (handle != 0))
			{
				// allocate a socket
				int l2cap_socket = socket(AF_BLUETOOTH, SOCK_SEQPACKET, BTPROTO_L2CAP);
				if (l2cap_socket < 0)
				{
					if (ConsoleVerbosity > 1)
						std::cout << "[" << getTimeISO8601(true) << "] " << ConsoleRed << "[" << ba2string(TheBTAddress) << "] Failed to create L2CAP socket: " << strerror(errno) << " (" << errno << ")" << ConsoleReset << std::endl;
				}
				else
				{
					/* Set up source address */
					struct sockaddr_l2 srcaddr;
					memset(&srcaddr, 0, sizeof(srcaddr));
					srcaddr.l2_family = AF_BLUETOOTH;
					srcaddr.l2_cid = htobs(ATT_CID);
					srcaddr.l2_bdaddr_type = BDADDR_LE_RANDOM;
					if (bind(l2cap_socket, (struct sockaddr*)&srcaddr, sizeof(srcaddr)) < 0)
					{
						if (ConsoleVerbosity > 1)
							std::cout << "[" << getTimeISO8601(true) << "] " << ConsoleRed << "[" << ba2string(TheBTAddress) << "] Failed to bind L2CAP socket: " << strerror(errno) << " (" << errno << ")" << ConsoleReset << std::endl;
						close(l2cap_socket);
					}
					else
					{
						/* Set up destination address */
						struct sockaddr_l2 dstaddr;
						memset(&dstaddr, 0, sizeof(dstaddr));
						dstaddr.l2_family = AF_BLUETOOTH;
						dstaddr.l2_cid = htobs(ATT_CID);
						dstaddr.l2_bdaddr_type = bRandomAddress ? BDADDR_LE_RANDOM : BDADDR_LE_PUBLIC;
						bacpy(&dstaddr.l2_bdaddr, &TheBTAddress);
						if (connect(l2cap_socket, (struct sockaddr*)&dstaddr, sizeof(dstaddr)) < 0)
						{
							if (ConsoleVerbosity > 1)
								std::cout << "[" << getTimeISO8601(true) << "] " << ConsoleRed << "[" << ba2string(TheBTAddress) << "] Failed to connect L2CAP: " << strerror(errno) << " (" << errno << ")" << ConsoleReset << std::endl;
							close(l2cap_socket);
						}
						else
						{
							if (ConsoleVerbosity > 1)
								std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] Connected L2CAP LE connection on ATT channel: " << ATT_CID << (dstaddr.l2_bdaddr_type==BDADDR_LE_PUBLIC ? " BDADDR_LE_PUBLIC" : " BDADDR_LE_RANDOM") << std::endl;

							unsigned char buf[HCI_MAX_EVENT_SIZE] = { 0 };
							std::vector<BlueToothService> BTServices;
							// First we query the device to get the list of SERVICES.
							// What I end up with is a starting handle, ending handle, and either 16 bit or 128 bit UUID for the service.
							GATT_DeclarationPacket primary_service_declaration = { BT_ATT_OP_READ_BY_GRP_TYPE_REQ, 0x0001, 0xffff, GATT_PRIM_SVC_UUID };
							do {
								if (ConsoleVerbosity > 1)
									std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] ==> Read By Group Type Request, GATT Primary Service Declaration, Handles: 0x" << std::hex << std::setw(4) << std::setfill('0') << primary_service_declaration.starting_handle << "..0x" << std::hex << std::setw(4) << std::setfill('0') << primary_service_declaration.ending_handle << std::endl;
								if (-1 == send(l2cap_socket, &primary_service_declaration, sizeof(primary_service_declaration), 0))
									buf[0] = BT_ATT_OP_ERROR_RSP;
								else
								{
									auto bufDataLen = recv(l2cap_socket, buf, sizeof(buf), 0);
									if (-1 == bufDataLen)
										buf[0] = BT_ATT_OP_ERROR_RSP;
									else
									{
										if (buf[0] == BT_ATT_OP_READ_BY_GRP_TYPE_RSP)
										{
											for (auto AttributeOffset = 2; AttributeOffset < bufDataLen; AttributeOffset += buf[1])
											{
												if (buf[1] == 6) // length of Handle/Value Pair
												{
													struct bt_attribute_data_uuid16 { uint16_t starting_handle; uint16_t ending_handle; uint16_t UUID; } *attribute_data = (bt_attribute_data_uuid16*)&(buf[AttributeOffset]);
													bt_uuid_t theUUID;
													bt_uuid16_create(&theUUID, attribute_data->UUID);
													if (ConsoleVerbosity > 1)
														std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== Handles: 0x" << std::hex << std::setw(4) << std::setfill('0') << attribute_data->starting_handle << "..0x" << std::setw(4) << std::setfill('0') << attribute_data->ending_handle << " UUID: " << bt_UUID_2_String(&theUUID) << std::endl;
													primary_service_declaration.starting_handle = attribute_data->ending_handle + 1;
													BlueToothService bts = { theUUID, attribute_data->starting_handle, attribute_data->ending_handle };
													BTServices.push_back(bts);
												}
												else if (buf[1] == 20) // length of Handle/Value Pair
												{
													// UUID: 57485f534b434f525f494c4c45544e49 = WH_SKCOR_ILLETNI
													struct bt_attribute_data_uuid128 { uint16_t starting_handle; uint16_t ending_handle; uint128_t UUID; } *attribute_data = (bt_attribute_data_uuid128*)&(buf[AttributeOffset]);
													// reverse bitorder of 128 bit UUID
													uint128_t UUID_data({ attribute_data->UUID.data[15], attribute_data->UUID.data[14], attribute_data->UUID.data[13], attribute_data->UUID.data[12], attribute_data->UUID.data[11], attribute_data->UUID.data[10], attribute_data->UUID.data[9], attribute_data->UUID.data[8], attribute_data->UUID.data[7], attribute_data->UUID.data[6], attribute_data->UUID.data[5], attribute_data->UUID.data[4], attribute_data->UUID.data[3], attribute_data->UUID.data[2], attribute_data->UUID.data[1], attribute_data->UUID.data[0] });
													bt_uuid_t theUUID;
													bt_uuid128_create(&theUUID, UUID_data);
													if (ConsoleVerbosity > 1)
														std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== Handles: 0x" << std::hex << std::setw(4) << std::setfill('0') << attribute_data->starting_handle << "..0x" << std::setw(4) << std::setfill('0') << attribute_data->ending_handle << " UUID: " << bt_UUID_2_String(&theUUID) << std::endl;
													primary_service_declaration.starting_handle = attribute_data->ending_handle + 1;
													BlueToothService bts = { theUUID, attribute_data->starting_handle, attribute_data->ending_handle };
													BTServices.push_back(bts);
												}
											}
										}
									}
								}
							} while (buf[0] != BT_ATT_OP_ERROR_RSP);
							if (ConsoleVerbosity > 1)
								std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_READ_BY_GRP_TYPE_REQ GATT_PRIM_SVC_UUID BT_ATT_OP_ERROR_RSP" << std::endl;

							// Next I go through my stored set of SERVICES requesting CHARACTERISTICS based on the combination of starting handle and ending handle
							for (auto bts = BTServices.begin(); bts != BTServices.end(); bts++)
							{
								GATT_DeclarationPacket gatt_include_declaration = { BT_ATT_OP_READ_BY_TYPE_REQ, bts->starting_handle, bts->ending_handle, GATT_INCLUDE_UUID };
								do {
									if (ConsoleVerbosity > 1)
										std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] ==> Read By Type Request, GATT Include Declaration, Handles: 0x" << std::hex << std::setw(4) << std::setfill('0') << gatt_include_declaration.starting_handle << "..0x" << std::hex << std::setw(4) << std::setfill('0') << gatt_include_declaration.ending_handle << std::endl;
									if (-1 == send(l2cap_socket, &gatt_include_declaration, sizeof(gatt_include_declaration), 0))
										buf[0] = BT_ATT_OP_ERROR_RSP;
									else
									{
										auto bufDataLen = recv(l2cap_socket, buf, sizeof(buf), 0);
										if (-1 == bufDataLen)
											buf[0] = BT_ATT_OP_ERROR_RSP;
										else
										{
											// TODO: Here I need to interpret the buffer, figure out what the maximum handle is, and increase the starting handle
											buf[0] = BT_ATT_OP_ERROR_RSP; // Since I'm not interpreting this response right now, I'm assigning the buffer that moves us to the next feature.
										}
									}
								} while (buf[0] != BT_ATT_OP_ERROR_RSP);
								if (ConsoleVerbosity > 1)
									std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_INCLUDE_UUID BT_ATT_OP_ERROR_RSP" << std::endl;

								GATT_DeclarationPacket gatt_characteristic_declaration = { BT_ATT_OP_READ_BY_TYPE_REQ, bts->starting_handle, bts->ending_handle, GATT_CHARAC_UUID };
								do {
									if (ConsoleVerbosity > 1)
										std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x" << std::hex << std::setw(4) << std::setfill('0') << gatt_characteristic_declaration.starting_handle << "..0x" << std::hex << std::setw(4) << std::setfill('0') << gatt_characteristic_declaration.ending_handle << std::endl;
									if (-1 == send(l2cap_socket, &gatt_characteristic_declaration, sizeof(gatt_characteristic_declaration), 0))
										buf[0] = BT_ATT_OP_ERROR_RSP;
									else
									{
										auto bufDataLen = recv(l2cap_socket, buf, sizeof(buf), 0);
										if (-1 == bufDataLen)
											buf[0] = BT_ATT_OP_ERROR_RSP;
										else
										{
											if (buf[0] == BT_ATT_OP_READ_BY_TYPE_RSP)
											{
												for (auto AttributeOffset = 2; AttributeOffset < bufDataLen; AttributeOffset += buf[1])
												{
													BlueToothServiceCharacteristic Characteristic({ 0 });
													if (buf[1] == 7) // length of Handle/Value Pair
													{
														struct __attribute__((__packed__)) bt_attribute_data { uint16_t starting_handle; uint8_t properties; uint16_t ending_handle; uint16_t UUID; } *attribute_data = (bt_attribute_data*)&(buf[AttributeOffset]);
														bt_uuid_t theUUID;
														bt_uuid16_create(&theUUID, attribute_data->UUID);
														Characteristic.starting_handle = attribute_data->starting_handle;
														Characteristic.ending_handle = attribute_data->ending_handle;
														Characteristic.properties = attribute_data->properties;
														Characteristic.theUUID = theUUID;
													}
													else if (buf[1] == 21) // length of Handle/Value Pair
													{
														struct __attribute__((__packed__)) bt_attribute_data { uint16_t starting_handle; uint8_t properties; uint16_t ending_handle; uint128_t UUID; } *attribute_data = (bt_attribute_data*)&(buf[AttributeOffset]);
														// reverse bitorder of 128 bit UUID
														uint128_t UUID_data({ attribute_data->UUID.data[15], attribute_data->UUID.data[14], attribute_data->UUID.data[13], attribute_data->UUID.data[12], attribute_data->UUID.data[11], attribute_data->UUID.data[10], attribute_data->UUID.data[9], attribute_data->UUID.data[8], attribute_data->UUID.data[7], attribute_data->UUID.data[6], attribute_data->UUID.data[5], attribute_data->UUID.data[4], attribute_data->UUID.data[3], attribute_data->UUID.data[2], attribute_data->UUID.data[1], attribute_data->UUID.data[0] });
														bt_uuid_t theUUID;
														bt_uuid128_create(&theUUID, UUID_data);
														Characteristic.starting_handle = attribute_data->starting_handle;
														Characteristic.ending_handle = attribute_data->ending_handle;
														Characteristic.properties = attribute_data->properties;
														Characteristic.theUUID = theUUID;
													}
													if (ConsoleVerbosity > 1)
													{
														std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== Handles: 0x" << std::hex << std::setw(4) << std::setfill('0') << Characteristic.starting_handle;
														std::cout << "..0x" << std::setw(4) << std::setfill('0') << Characteristic.ending_handle;
														std::cout << " Characteristic Properties: 0x" << std::setw(2) << std::setfill('0') << unsigned(Characteristic.properties);
														std::cout << " UUID: " << bt_UUID_2_String(&Characteristic.theUUID) << std::endl;
														std::cout << "[                   ] [" << ba2string(TheBTAddress) << "] <== Service: 0x" << std::hex << std::setw(2) << std::setfill('0') << bts->ending_handle << " Characteristic: 0x" << std::setw(4) << Characteristic.ending_handle << " UUID: " << bt_UUID_2_String(&Characteristic.theUUID) << std::endl;
													}
													gatt_characteristic_declaration.starting_handle = Characteristic.ending_handle;
													bts->characteristics.push_back(Characteristic);
												}
											}
										}
									}
								} while (buf[0] != BT_ATT_OP_ERROR_RSP);
								if (ConsoleVerbosity > 1)
									std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_READ_BY_TYPE_REQ GATT_CHARAC_UUID BT_ATT_OP_ERROR_RSP" << std::endl;
							}

							if (ConsoleVerbosity > 1)
							{
								// List accumulated Services
								for (auto & bts : BTServices)
								{
									std::cout << "[-------------------] Service Handles: 0x" << std::hex << std::setw(4) << std::setfill('0') << bts.starting_handle;
									std::cout << "..0x" << std::setw(4) << std::setfill('0') << bts.ending_handle;
									std::cout << " UUID: " << std::hex << std::setw(4) << std::setfill('0') << bt_UUID_2_String(&(bts.theUUID)) << std::endl;
									for (auto & btsc : bts.characteristics)
									{
										std::cout << "[                   ] Characteristic Handles: 0x" << std::hex << std::setw(4) << std::setfill('0') << btsc.starting_handle;
										std::cout << "..0x" << std::setw(4) << std::setfill('0') << btsc.ending_handle;
										std::cout << " UUID: " << bt_UUID_2_String(&btsc.theUUID);
										std::cout << " Properties: 0x" << std::setw(2) << std::setfill('0') << unsigned(btsc.properties);
										if ((btsc.properties & 0x01) == 0x01)
											std::cout << " (Broadcast)";
										if ((btsc.properties & 0x02) == 0x02)
											std::cout << " (Read)";
										if ((btsc.properties & 0x04) == 0x04)
											std::cout << " (Write Without Response)";
										if ((btsc.properties & 0x08) == 0x08)
											std::cout << " (Write)";
										if ((btsc.properties & 0x10) == 0x10)
											std::cout << " (Notify)";
										if ((btsc.properties & 0x20) == 0x20)
											std::cout << " (Indicate)";
										if ((btsc.properties & 0x40) == 0x40)
											std::cout << " (Authenticated Signed Writes)";
										if ((btsc.properties & 0x80) == 0x80)
											std::cout << " (Extended Properties)";
										std::cout << std::endl;
									}
								}
							}

#ifdef BT_GET_INFORMATION
							// Loop Through Govee services, request information on the handles.
							// I'm not storing or doing anything with this information right now, but the android app does it, so I'm repeating the sequence.
							buf[0] = 0;
							for (auto bts = BTServices.begin(); (bts != BTServices.end() && (buf[0] != BT_ATT_OP_ERROR_RSP)); bts++)
							{
								bt_uuid_t INTELLI_ROCKS_HW;
								bt_uuid128_create(&INTELLI_ROCKS_HW, { 0x57, 0x48, 0x5f, 0x53, 0x4b, 0x43, 0x4f, 0x52, 0x5f, 0x49, 0x4c, 0x4c, 0x45, 0x54, 0x4e, 0x49 });
								if (bts->theUUID == INTELLI_ROCKS_HW)
									for (auto btsc = bts->characteristics.begin(); btsc != bts->characteristics.end(); btsc++)
									{
										struct __attribute__((__packed__)) { uint8_t opcode; uint16_t starting_handle; uint16_t ending_handle; } gatt_information = { BT_ATT_OP_FIND_INFO_REQ, btsc->ending_handle, btsc->ending_handle };
										gatt_information.starting_handle++;
										gatt_information.ending_handle++;
										gatt_information.ending_handle++;
										if (ConsoleVerbosity > 0)
											std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] ==> Find Information Request, Handles: 0x" << std::hex << std::setw(4) << std::setfill('0') << gatt_information.starting_handle << "..0x" << std::hex << std::setw(4) << std::setfill('0') << gatt_information.ending_handle << std::endl;
										if (-1 == send(l2cap_socket, &gatt_information, sizeof(gatt_information), 0))
											buf[0] = BT_ATT_OP_ERROR_RSP;
										else
										{
											auto bufDataLen = recv(l2cap_socket, buf, sizeof(buf), 0);
											if (-1 == bufDataLen)
												buf[0] = BT_ATT_OP_ERROR_RSP;
											else
											{
												if ((buf[0] == BT_ATT_OP_FIND_INFO_RSP) && (buf[1] == 0x01)) // UUID Format: 16-bit UUIDs (0x01)
												{
													for (auto AttributeOffset = 2; AttributeOffset < bufDataLen; AttributeOffset += 4)
													{
														// UUID: 2902 Client Characteristic Configuration
														// UUID: 2901 Characteristic User Description
														struct __attribute__((__packed__)) bt_attribute_data { uint16_t handle; uint16_t UUID; } *attribute_data = (bt_attribute_data*)&(buf[AttributeOffset]);
														bt_uuid_t theUUID;
														bt_uuid16_create(&theUUID, attribute_data->UUID);
														if (ConsoleVerbosity > 0)
														{
															std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== Handle: 0x" << std::hex << std::setw(4) << std::setfill('0') << attribute_data->handle;
															std::cout << " UUID: " << bt_UUID_2_String(&theUUID);
															std::cout << std::endl;
														}
													}
												}
											}
										}
									}
							}
#endif // BT_GET_INFORMATION
							std::array<uint8_t, 16> SessionKey{ 0 };
							uint16_t bt_Handle_DeviceData(0);	// 494e5445-4c4c-495f-524f-434b535f2011
							uint16_t bt_Handle_RequestData(0);	// 494e5445-4c4c-495f-524f-434b535f2012
							uint16_t bt_Handle_ReturnData(0);	// 494e5445-4c4c-495f-524f-434b535f2013
							uint16_t bt_Handle_AuthWrite(0);	// 00010203-0405-0607-0809-0a0b0c0d1910
							uint16_t bt_Handle_AuthNotify(0);	// 02f00000-0000-0000-0000-00000000fe01
							uint16_t bt_Handle_NordicRX(0);		// 6e400002-b5a3-f393-e0a9-e50e24dcca9e
							uint16_t bt_Handle_NordicTX(0);		// 6e400003-b5a3-f393-e0a9-e50e24dcca9e
							bool bDeviceData_WriteWithoutResponse(false); // 494e5445-4c4c-495f-524f-434b535f2011
							bool bRequestData_WriteWithoutResponse(false); // 494e5445-4c4c-495f-524f-434b535f2012
							// This loops through and enables notification on each of the Govee service handles
							buf[0] = 0;
							for (auto bts = BTServices.begin(); (bts != BTServices.end() && (buf[0] != BT_ATT_OP_ERROR_RSP)); bts++)
							{
								bt_uuid_t INTELLI_ROCKS_SERVICE; bt_uuid128_create(&INTELLI_ROCKS_SERVICE, { 0x49, 0x4e, 0x54, 0x45, 0x4c, 0x4c, 0x49, 0x5f, 0x52, 0x4f, 0x43, 0x4b, 0x53, 0x5f, 0x48, 0x57 });
								bt_uuid_t INTELLI_ROCKS_DEVICE; bt_uuid128_create(&INTELLI_ROCKS_DEVICE,   { 0x49, 0x4e, 0x54, 0x45, 0x4c, 0x4c, 0x49, 0x5f, 0x52, 0x4f, 0x43, 0x4b, 0x53, 0x5f, 0x20, 0x11 });
								bt_uuid_t INTELLI_ROCKS_COMMAND; bt_uuid128_create(&INTELLI_ROCKS_COMMAND, { 0x49, 0x4e, 0x54, 0x45, 0x4c, 0x4c, 0x49, 0x5f, 0x52, 0x4f, 0x43, 0x4b, 0x53, 0x5f, 0x20, 0x12 });
								bt_uuid_t INTELLI_ROCKS_DATA; bt_uuid128_create(&INTELLI_ROCKS_DATA,       { 0x49, 0x4e, 0x54, 0x45, 0x4c, 0x4c, 0x49, 0x5f, 0x52, 0x4f, 0x43, 0x4b, 0x53, 0x5f, 0x20, 0x13 });
								//bt_uuid_t INTELLI_ROCKS_14; bt_uuid128_create(&INTELLI_ROCKS_14,         { 0x49, 0x4e, 0x54, 0x45, 0x4c, 0x4c, 0x49, 0x5f, 0x52, 0x4f, 0x43, 0x4b, 0x53, 0x5f, 0x20, 0x14 });
								bt_uuid_t GOVEE_AUTH_SERVICE; bt_uuid128_create(&GOVEE_AUTH_SERVICE, { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x19, 0x10 });
								bt_uuid_t GOVEE_AUTH_NOTIFY;  bt_uuid128_create(&GOVEE_AUTH_NOTIFY,  { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x2b, 0x10 });
								bt_uuid_t GOVEE_AUTH_WRITE;   bt_uuid128_create(&GOVEE_AUTH_WRITE,   { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x2b, 0x11 });
								bt_uuid_t GOVEE_AUTH_CONFIG;  bt_uuid128_create(&GOVEE_AUTH_CONFIG,  { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x2b, 0x12 });
								bt_uuid_t TELINK_OTA_SERVICE; bt_uuid128_create(&TELINK_OTA_SERVICE, { 0x02, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfe, 0x00 });
								bt_uuid_t TELINK_OTA_C0;      bt_uuid128_create(&TELINK_OTA_C0,      { 0x02, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00 });
								bt_uuid_t TELINK_OTA_C1;      bt_uuid128_create(&TELINK_OTA_C1,      { 0x02, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x01 });
								bt_uuid_t TELINK_OTA_C2;      bt_uuid128_create(&TELINK_OTA_C2,      { 0x02, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x02 });
								bt_uuid_t TELINK_OTA_C3;      bt_uuid128_create(&TELINK_OTA_C3,      { 0x02, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x03 });
								bt_uuid_t NORDIC_UART_SERVICE; bt_uuid128_create(&NORDIC_UART_SERVICE, { 0x6e, 0x40, 0x00, 0x01, 0xb5, 0xa3, 0xf3, 0x93, 0xe0, 0xa9, 0xe5, 0x0e, 0x24, 0xdc, 0xca, 0x9e });
								bt_uuid_t NORDIC_UART_RX;      bt_uuid128_create(&NORDIC_UART_RX, { 0x6e, 0x40, 0x00, 0x02, 0xb5, 0xa3, 0xf3, 0x93, 0xe0, 0xa9, 0xe5, 0x0e, 0x24, 0xdc, 0xca, 0x9e });
								bt_uuid_t NORDIC_UART_TX;      bt_uuid128_create(&NORDIC_UART_TX, { 0x6e, 0x40, 0x00, 0x03, 0xb5, 0xa3, 0xf3, 0x93, 0xe0, 0xa9, 0xe5, 0x0e, 0x24, 0xdc, 0xca, 0x9e });
								if (bts->theUUID == INTELLI_ROCKS_SERVICE)
									for (auto & btsc : bts->characteristics)
									{
										if (btsc.theUUID == INTELLI_ROCKS_DEVICE)
										{
											bt_Handle_DeviceData = btsc.ending_handle;
											bDeviceData_WriteWithoutResponse = (btsc.properties & 0x04) == 0x04; // Write Without Response
										}
										else if (btsc.theUUID == INTELLI_ROCKS_COMMAND)
										{
											bt_Handle_RequestData = btsc.ending_handle;
											bRequestData_WriteWithoutResponse = (btsc.properties & 0x04) == 0x04; // Write Without Response
										}
										else if (btsc.theUUID == INTELLI_ROCKS_DATA)
											bt_Handle_ReturnData = btsc.ending_handle;
										if (btsc.properties & 0x10) // Notify
											buf[0] = BlueZ_HCI_GATT_EnableNotification(TheBTAddress, btsc.ending_handle, l2cap_socket);
									}
								if (bts->theUUID == GOVEE_AUTH_SERVICE)
									for (auto& btsc : bts->characteristics)
									{
										if (btsc.theUUID == GOVEE_AUTH_WRITE)
											bt_Handle_AuthWrite = btsc.ending_handle;
										else if (btsc.theUUID == GOVEE_AUTH_NOTIFY)
											bt_Handle_AuthNotify = btsc.ending_handle;
										if (btsc.properties & 0x10) // Notify
											buf[0] = BlueZ_HCI_GATT_EnableNotification(TheBTAddress, btsc.ending_handle, l2cap_socket);
									}
								if (bts->theUUID == TELINK_OTA_SERVICE)
									for (auto& btsc : bts->characteristics)
										if (btsc.properties & 0x10) // Notify
											buf[0] = BlueZ_HCI_GATT_EnableNotification(TheBTAddress, btsc.ending_handle, l2cap_socket);
								if (bts->theUUID == NORDIC_UART_SERVICE)
									for (auto& btsc : bts->characteristics)
									{
										if (btsc.theUUID == NORDIC_UART_RX)
											bt_Handle_NordicRX = btsc.ending_handle;
										if (btsc.theUUID == NORDIC_UART_TX)
											bt_Handle_NordicTX = btsc.ending_handle;
										if (btsc.properties & 0x10) // Notify
											buf[0] = BlueZ_HCI_GATT_EnableNotification(TheBTAddress, btsc.ending_handle, l2cap_socket);
									}
							}

							if (bt_Handle_AuthNotify != 0) // Govee Devices with encryption enabled have an AUTH_NOTIFY handle
							{
								// The following made a read request to the AUTH_CONFIG handle, which resulted in a notification from the AUTH_NOTIFY handle with the 16 byte value of 0201000002010000000000000000000000000000
								// it was in the Govee App and doesn't apper to be required for the authentication process, so I'm not sure what it's for, but here is the log of the interaction:
								// [2026-05-21T11:38:19] [D0:35:33:33:44:03] ==> BT_ATT_OP_READ_REQ Handle: 0025 (AUTH_CONFIG)
								// [2026-05-21T11:38:19] [D0:35:33:33:44:03] <== BT_ATT_OP_READ_RSP 0201000002010000000000000000000000000000
#ifdef BT_AUTH_CONFIG_READ
								struct __attribute__((__packed__)) { uint8_t opcode; uint16_t handle; } GATT_ReadRequestPacket = { BT_ATT_OP_READ_REQ, bt_Handle_AuthConfig };
								if (ConsoleVerbosity > 1)
								{
									std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] ==> BT_ATT_OP_READ_REQ Handle: ";
									std::cout << std::hex << std::setfill('0') << std::setw(4) << GATT_ReadRequestPacket.handle;
									std::cout << " (AUTH_CONFIG)" << std::endl;
								}
								if (-1 != send(l2cap_socket, &GATT_ReadRequestPacket, sizeof(GATT_ReadRequestPacket), 0))
								{
									auto bufDataLen = recv(l2cap_socket, buf, sizeof(buf), 0);
									if (bufDataLen > 1)
									{
										if (buf[0] == BT_ATT_OP_READ_RSP)
										{
											// Success: <== BT_ATT_OP_READ_RSP 0201000002010000000000000000000000000000
											if (ConsoleVerbosity > 1)
											{
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_READ_RSP ";
												for (auto index = 1; index < bufDataLen; index++)
													std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(buf[index]);
												std::cout << std::endl;
											}
										}
										else if (buf[0] == BT_ATT_OP_HANDLE_VAL_NOT)
										{
											struct __attribute__((__packed__)) bt_handle_value { uint8_t opcode;  uint16_t handle; uint8_t value[20]; } *data = (bt_handle_value*)&(buf[0]);
											if (ConsoleVerbosity > 1)
											{
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_HANDLE_VAL_NOT";
												std::cout << " Handle: " << std::hex << std::setfill('0') << std::setw(4) << data->handle;
											}
											if (data->handle == bt_Handle_AuthNotify)
											{
												std::cout << " Auth Value: ";
												for (auto& iterator : data->value)
													std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
											}
											else
											{
												if (ConsoleVerbosity > 1)
												{
													std::cout << " Value: ";
													for (auto index = std::size_t(0); index < sizeof(data->value) / sizeof(data->value[0]); index++)
														std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(data->value[index]);
												}
											}
											if (ConsoleVerbosity > 1)
												std::cout << std::endl;
										}
										else if (buf[0] == BT_ATT_OP_ERROR_RSP)
										{
											struct __attribute__((__packed__)) bt_error { uint8_t opcode; uint8_t req_opcode; uint16_t handle; uint8_t errcode; } *result = (bt_error*)&(buf[0]);
											if (ConsoleVerbosity > 1)
											{
												// 01 0a 0000 04
												std::cout << "[                   ] [                 ] <== BT_ATT_OP_ERROR_RSP";
												std::cout << " Req Opcode: " << std::hex << std::setw(2) << std::setfill('0') << unsigned(result->req_opcode);
												std::cout << " Handle: " << std::hex << std::setw(4) << std::setfill('0') << result->handle;
												std::cout << " Error: " << std::dec << unsigned(result->errcode);
												std::cout << std::endl;
												std::cout << "[                   ] [                 ] <== ";
												for (auto index = 0; index < bufDataLen; index++)
													std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(buf[index]);
												std::cout << std::endl;
											}
										}
										else if (ConsoleVerbosity > 1)
										{
											std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== ";
											for (auto index = 0; index < bufDataLen; index++)
												std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(buf[index]);
											std::cout << std::endl;
										}
									}
									else if (bufDataLen == 1)
									{
										if (ConsoleVerbosity > 1)
											std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== No Response bufDataLen == 1 (0x" << std::hex << std::setfill('0') << std::setw(2) << buf[0] << ")" << std::endl;
									}
									else if (ConsoleVerbosity > 1)
										std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== No Response bufDataLen < 0" << std::endl;
								}
#endif // BT_AUTH_CONFIG_READ

								// According to what I understand from https://github.com/NHaag87/govee-api/blob/main/API_documentation/H5105_protocol.md
								// I want to create a write packet that the first two bytes of the buffer are 0xe7, 0x01 and the remaining 14 bytes of the buffer are 0x00, 
								// then encrypt the first 16 bytes of the buffer with AES-128-ECB using the hardcoded PSK, and then encrypt the last 4 bytes of the buffer with RC4 using the same PSK. 
								// The resulting 20 byte buffer is what I write to the Govee device as TX1 on the AUTH_WRITE GATT handle to enable encryption for subsequent communication.
								// I should then recieve data on the AUTH_NOTIFY GATT handle that I can decrypt with RC4 using the same PSK to confirm that encryption is enabled, and then
								// I can encrypt my commands with AES-128-ECB and RC4 as described above and write them to the AUTH_WRITE GATT handle.
								// the author refers to CCCDS. I had to look it up. 
								// In Bluetooth Low Energy (BLE), the Client Characteristic Configuration Descriptor (CCCD) is a 2‑byte attribute that 
								// controls whether a characteristic’s value is sent as a notification or indication to a client. Each bonded device 
								// has its own CCCD value, and reads/writes only affect that client’s configuration
								GATT_DataPacket TX1 = { BT_ATT_OP_WRITE_CMD, bt_Handle_AuthWrite, {0xe7, 0x01} };
								if (ConsoleVerbosity > 1)
								{
									std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] ==> BT_ATT_OP_WRITE_CMD      Handle: ";
									std::cout << std::hex << std::setfill('0') << std::setw(4) << TX1.handle << " Value: ";
									for (auto& iterator : TX1.buf)
										std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
									std::cout << " (TX1)" << std::endl;
								}
								GATT_DataPacketEncrypt(PreSharedKey, TX1);
								if (-1 != send(l2cap_socket, &TX1, sizeof(TX1), 0))
								{
									bool bWaitingForSessionKeyResponse = true;
									int RetryCount(4);
									while (bWaitingForSessionKeyResponse && RetryCount > 0)
									{
										auto bufDataLen = recv(l2cap_socket, buf, sizeof(buf), 0);
										RetryCount--;
										if (bufDataLen > 1)
										{
											if (buf[0] == BT_ATT_OP_WRITE_RSP)
											{
												if (ConsoleVerbosity > 1)
													std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_WRITE_RSP" << std::endl;
											}
											else if (buf[0] == BT_ATT_OP_HANDLE_VAL_NOT)
											{
												GATT_DataPacket *data = (GATT_DataPacket*)&(buf[0]);
												GATT_DataPacketDecrypt(PreSharedKey, *data);
												if (ConsoleVerbosity > 1)
												{
													std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_HANDLE_VAL_NOT";
													std::cout << " Handle: " << std::hex << std::setfill('0') << std::setw(4) << data->handle;
													std::cout << " Value: ";
													for (auto& iterator : data->buf)
														std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
												}
												if (data->handle == bt_Handle_AuthNotify)
												{
													assert(data->buf[0] == 0xE7 && data->buf[1] == 0x01);
													for (auto index = 0; index < 16; index++)
														SessionKey[index] = data->buf[2 + index];
													if (ConsoleVerbosity > 1)
													{
														std::cout << " (RX1) (SessionKey: ";
														for (auto& iterator : SessionKey)
															std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
														std::cout << ")";
													}
													bWaitingForSessionKeyResponse = false;
												}
												if (ConsoleVerbosity > 1)
													std::cout << std::endl;
											}
										}
										else if (bufDataLen == 1)
										{
											if (ConsoleVerbosity > 1)
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== No Response bufDataLen == 1 (0x" << std::hex << std::setfill('0') << std::setw(2) << buf[0] << ")" << std::endl;
										}
										else
										{
											if (ConsoleVerbosity > 1)
											{
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== No Response (0 bytes)" << std::endl;
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== Error: " << std::strerror(errno) << std::endl;
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== Retrying..." << std::endl;
											}
										}
									}
								}
								GATT_DataPacket TX2 = { BT_ATT_OP_WRITE_CMD, bt_Handle_AuthWrite, {0xe7, 0x02} };
								if (ConsoleVerbosity > 1)
								{
									std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] ==> BT_ATT_OP_WRITE_CMD      Handle: ";
									std::cout << std::hex << std::setfill('0') << std::setw(4) << TX2.handle << " Value: ";
									for (auto& iterator : TX2.buf)
										std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
									std::cout << " (TX2)" << std::endl;
								}
								GATT_DataPacketEncrypt(PreSharedKey, TX2);
								if (-1 != send(l2cap_socket, &TX2, sizeof(TX2), 0))
								{
									bool bWaitingForSessionKeyResponse = true;
									int RetryCount(4);
									while (bWaitingForSessionKeyResponse && RetryCount > 0)
									{
										auto bufDataLen = recv(l2cap_socket, buf, sizeof(buf), 0);
										RetryCount--;
										if (bufDataLen > 1)
										{
											if (buf[0] == BT_ATT_OP_WRITE_RSP)
											{
												if (ConsoleVerbosity > 1)
													std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_WRITE_RSP" << std::endl;
											}
											else if (buf[0] == BT_ATT_OP_HANDLE_VAL_NOT)
											{
												GATT_DataPacket* data = (GATT_DataPacket*)&(buf[0]);
												GATT_DataPacketDecrypt(PreSharedKey, *data);
												if (ConsoleVerbosity > 1)
												{
													std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_HANDLE_VAL_NOT";
													std::cout << " Handle: " << std::hex << std::setfill('0') << std::setw(4) << data->handle;
													std::cout << " Value: ";
													for (auto& iterator : data->buf)
														std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
												}
												if (data->handle == bt_Handle_AuthNotify)
												{
													bWaitingForSessionKeyResponse = false;
													if (ConsoleVerbosity > 1)
														std::cout << " (RX2)";
												}
												if (ConsoleVerbosity > 1)
													std::cout << std::endl;
											}
										}
										else if (bufDataLen == 1)
										{
											if (ConsoleVerbosity > 1)
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== No Response bufDataLen == 1 (0x" << std::hex << std::setfill('0') << std::setw(2) << buf[0] << ")" << std::endl;
										}
										else
										{
											if (ConsoleVerbosity > 1)
											{
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== No Response (0 bytes)" << std::endl;
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== Error: " << std::strerror(errno) << std::endl;
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== Retrying..." << std::endl;
											}
										}
									}
								}
							}

							std::queue<GATT_DataPacket> WritePacketQueue;
							if (ConnectedThermometerType == ThermometerType::RUUVI) // This is where I read the interactive device characteristics before I start a buld download
							{
								std::queue<GATT_ReadPacket> ReadPacketQueue;
								bt_uuid_t DEVICE_INFORMATION_SERVICE; bt_uuid16_create(&DEVICE_INFORMATION_SERVICE, 0x180A);
								bt_uuid_t MANUFACTURER_NAME_STRING; bt_uuid16_create(&MANUFACTURER_NAME_STRING, 0x2A29);
								bt_uuid_t MODEL_NUMBER_STRING; bt_uuid16_create(&MODEL_NUMBER_STRING, 0x2A24);
								bt_uuid_t SERIAL_NUMBER_STRING; bt_uuid16_create(&SERIAL_NUMBER_STRING, 0x2A25);
								bt_uuid_t FIRMWARE_REVISION_STRING; bt_uuid16_create(&FIRMWARE_REVISION_STRING, 0x2A26);
								bt_uuid_t HARDWARE_REVISION_STRING; bt_uuid16_create(&HARDWARE_REVISION_STRING, 0x2A27);
								for (auto bts = BTServices.begin(); (bts != BTServices.end() && (buf[0] != BT_ATT_OP_ERROR_RSP)); bts++)
									if (bts->theUUID == DEVICE_INFORMATION_SERVICE)
										for (auto& btsc : bts->characteristics)
											if (btsc.theUUID == MANUFACTURER_NAME_STRING || btsc.theUUID == MODEL_NUMBER_STRING || btsc.theUUID == SERIAL_NUMBER_STRING || btsc.theUUID == FIRMWARE_REVISION_STRING || btsc.theUUID == HARDWARE_REVISION_STRING)
												ReadPacketQueue.push({ BT_ATT_OP_READ_REQ, btsc.ending_handle });
								while (!ReadPacketQueue.empty())
								{
									auto pkt = ReadPacketQueue.front();
									if (ConsoleVerbosity > 1)
										std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] ==> BT_ATT_OP_READ_REQ" << " Handle: " << std::hex << std::setfill('0') << std::setw(4) << pkt.handle << std::endl;
									if (-1 == send(l2cap_socket, &pkt, sizeof(pkt), 0))
									{
										buf[0] = BT_ATT_OP_ERROR_RSP;
										std::cout << "[                   ] [" << ba2string(TheBTAddress) << "]" << ConsoleRed << " <== BT_ATT_OP_ERROR_RSP" << ConsoleReset << std::endl;
										break;
									}
									else
									{
										ReadPacketQueue.pop();
										auto bufDataLen = recv(l2cap_socket, buf, sizeof(buf), 0);
										if (bufDataLen > 0)
										{
											if (buf[0] == BT_ATT_OP_READ_RSP)
											{
												if (ConsoleVerbosity > 1)
												{
													std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_READ_RSP";
													std::cout << " Value: ";
												}
												if (ConsoleVerbosity > 2)
												{
													for (auto index = 1; index < bufDataLen; index++)
														std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(buf[index]);
													std::cout << " : ";
												}
												if (ConsoleVerbosity > 1)
												{
													for (auto index = 1; index < bufDataLen; index++)
														std::cout << char(buf[index]);
													std::cout << std::endl;
												}
											}
										}
									}
								}
								if (bt_Handle_NordicRX != 0)
								{
									GATT_DataPacket MyRequest({ static_cast<uint8_t>(BT_ATT_OP_WRITE_CMD), bt_Handle_NordicRX,{ 0x3A, 0x3A, 0x11 } });
									time(&TimeDownloadStart);
									time_t TimeDownloadOld(TimeDownloadStart - (3600 * 24 * 10)); // 10 days ago
									//time_t TimeDownloadOld(TimeDownloadStart - (3600)); // 1 hour ago
									if (TheDevice.GetLastDownload() > TimeDownloadOld)
										TimeDownloadOld = TheDevice.GetLastDownload();
									MyRequest.buf[3] = (uint8_t)((TimeDownloadStart >> 24U) & 0xFFU); // from re_log_write_timestamp https://github.com/ruuvi/ruuvi.endpoints.c/blob/5a0cf2428d816740b01cb4403b75575eff78b9a3/src/ruuvi_endpoints.c#L126
									MyRequest.buf[4] = (uint8_t)((TimeDownloadStart >> 16U) & 0xFFU);
									MyRequest.buf[5] = (uint8_t)((TimeDownloadStart >> 8U) & 0xFFU);
									MyRequest.buf[6] = (uint8_t)(TimeDownloadStart & 0xFFU);
									MyRequest.buf[7] = (uint8_t)((TimeDownloadOld >> 24U) & 0xFFU);
									MyRequest.buf[8] = (uint8_t)((TimeDownloadOld >> 16U) & 0xFFU);
									MyRequest.buf[9] = (uint8_t)((TimeDownloadOld >> 8U) & 0xFFU);
									MyRequest.buf[10] = (uint8_t)(TimeDownloadOld & 0xFFU);
									WritePacketQueue.push(MyRequest);
								}
							}
							else // ConnectedThermometerType == ThermometerType::GOVEE (One of the many types of Govee devices)
							{
#ifdef DEBUG
#define TEST_COMMANDS
#endif
#ifdef TEST_COMMANDS
								for (auto command = uint8_t(0); command < uint8_t(0x10); command++)
									WritePacketQueue.push({ static_cast<uint8_t>(BT_ATT_OP_WRITE_REQ), bt_Handle_DeviceData, {0xaa, command} });
								WritePacketQueue.push({ static_cast<uint8_t>(BT_ATT_OP_WRITE_REQ), bt_Handle_RequestData, {0x33, 0x02} });
#else
								WritePacketQueue.push({ static_cast<uint8_t>(bDeviceData_WriteWithoutResponse ? BT_ATT_OP_WRITE_CMD : BT_ATT_OP_WRITE_REQ), bt_Handle_DeviceData, {0xaa, 0x08} }); // Request battery level
								WritePacketQueue.push({ static_cast<uint8_t>(bDeviceData_WriteWithoutResponse ? BT_ATT_OP_WRITE_CMD : BT_ATT_OP_WRITE_REQ), bt_Handle_DeviceData, {0xaa, 0x0c} }); // Request Request MAC address and serial
								WritePacketQueue.push({ static_cast<uint8_t>(bDeviceData_WriteWithoutResponse ? BT_ATT_OP_WRITE_CMD : BT_ATT_OP_WRITE_REQ), bt_Handle_DeviceData, {0xaa, 0x0d} }); // Request Hardware Version
								WritePacketQueue.push({ static_cast<uint8_t>(bDeviceData_WriteWithoutResponse ? BT_ATT_OP_WRITE_CMD : BT_ATT_OP_WRITE_REQ), bt_Handle_DeviceData, {0xaa, 0x0e} }); // Request Firmware Version
#endif

								GATT_DataPacket MyRequest({ static_cast<uint8_t>(bRequestData_WriteWithoutResponse ? BT_ATT_OP_WRITE_CMD : BT_ATT_OP_WRITE_REQ), bt_Handle_RequestData, {0x33, 0x01} });
								time(&TimeDownloadStart);
								TimeDownloadStart = (TimeDownloadStart / 60) * 60; // trick to align time on minute interval
								uint16_t DataPointsToRequest = 0xffff;
								if (((TimeDownloadStart - TheDevice.GetLastDownload()) / 60) < 0xffff)
									DataPointsToRequest = uint16_t((TimeDownloadStart - TheDevice.GetLastDownload()) / 60);
#ifdef DEBUG
								DataPointsToRequest = 123; // this saves a huge amount of time
#endif // DEBUG
								MyRequest.buf[2] = uint8_t(DataPointsToRequest >> 8);
								MyRequest.buf[3] = uint8_t(DataPointsToRequest);
								MyRequest.buf[4] = uint8_t(0x00);
								MyRequest.buf[5] = uint8_t(0x01);
								WritePacketQueue.push(MyRequest);
							}
							//WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, bt_Handle_RequestData, {0x33,0x01,0x3d,0xee,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xe0} });
							//WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, bt_Handle_RequestData, {0x33,0x01,0x70,0x81,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xc2} });
							// The following while loop attempts to read from the non-blocking socket.
							// As long as the read call simply times out, we sleep for 100 microseconds and try again.
								//WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, 0x0035, {0xaa,0x0e,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xa4} });
								//WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, 0x0035, {0xaa,0x0e,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xa4} });
								//WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, 0x0035, {0xaa,0x0d,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xa7} });
								//WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, 0x0035, {0x33,0x10,0x59,0x77,0xaa,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xa6} });
							// For each of the above, I got both a write response and a handle notification from handle 0x0035
								//WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, 0x002d, {0x33,0x02,0x00,0x81,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x31} });
								//WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, 0x002d, {0x33,0x01,0x3d,0xee,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xe0} });
							// For each of the above, I got both a write response and a handle notification from handle 0x002d
							// then I get 89 notifications on handle 0x0031
							// The first three handle 0x0031 packets have values:
							// Value: 3dee021250020e67020e65020e65020e66020e66
							// Value: 3de8020e68020e66020e66020e66020e65020e66
							// Value: 3de2020e64020e6602124d02124f02124c020e5f
							// I'm guessing that the last packet send a command 0x3301 followed by a starting address of 0x3dee and a finishing address of 0x0001
							// I had data in my app from about 11 days ago, and if this data is stored in minute increments, 3dee = 15854, and 1584/60/24 = 11 days
							//	WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, 0x002d, {0xaa,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xab} });
							// After that, I got 6 more notifications, then a write response, and then 113 notifications
							//	WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, 0x002d, {0xaa,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xab} });
							// After that, I got 5 more notifications, then a write response, and then 92 notifications
							// This patern kept up with notifications on handle 0x0031 until the value counted down to zero.
							// Here's the last three Value Notifications:
							// Value: 000e016377016377016377016377016377016377
							// Value: 0008016377016377016377016377016377016377
							// Value: 0002016377015f8fffffffffffffffffffffffff
							// Then there was a notification on handle 0x002d
							// Value: ee010a53000000000000000000000000000000b6
							// There were 2644 Notification packets on Handle 31,
							bool bDownloadInProgress(!WritePacketQueue.empty());
							while (bDownloadInProgress)
							{
								auto pkt = WritePacketQueue.front();
								if (!WritePacketQueue.empty())
								{
									auto sizetosend = sizeof(pkt);
									if (ConnectedThermometerType == ThermometerType::RUUVI)
										sizetosend = 3 + 3 + 8; // 3 bytes bt header + 3 bytes ruuvi header + 8 bytes payload
									if (ConsoleVerbosity > 1)
									{
										std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] ==> ";
										switch (pkt.opcode)
										{
										case BT_ATT_OP_READ_REQ:
											std::cout << "BT_ATT_OP_READ_REQ";
											break;
										case BT_ATT_OP_WRITE_REQ:
											std::cout << "BT_ATT_OP_WRITE_REQ";
											break;
										case BT_ATT_OP_WRITE_CMD:
											std::cout << "BT_ATT_OP_WRITE_CMD";
											break;
										}
										std::cout << "      Handle: " << std::hex << std::setfill('0') << std::setw(4) << pkt.handle << " Value: ";
										for (auto index = 0; index < (sizetosend-3); index++)
											std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(pkt.buf[index]);
										if (pkt.handle == bt_Handle_RequestData) // INTELLI_ROCKS_COMMAND
										{
											if (pkt.buf[0] == 0x33 && pkt.buf[1] == 0x01)
												std::cout << " (Data Request: " << std::dec << ((uint16_t(pkt.buf[2]) << 8) | uint16_t(pkt.buf[3])) << " points)";
											if (pkt.buf[0] == 0xaa && pkt.buf[1] == 0x01)
												std::cout << " (Keep Alive)";
										}
										else if (pkt.handle == bt_Handle_DeviceData) // INTELLI_ROCKS_DEVICE
										{
											if (pkt.buf[0] == 0xaa)
											{
												switch (pkt.buf[1])
												{
												case 0x01:
												case 0x0a:
													std::cout << " (Current Measurement Request)";
													break;
												case 0x03:
													std::cout << " (Humidity Alarm Request)";
													break;
												case 0x04:
													std::cout << " (Temperature Alarm Request)";
													break;
												case 0x06:
													std::cout << " (Humidity Offset Request)";
													break;
												case 0x07:
													std::cout << " (Temperature Offset Request)";
													break;
												case 0x08:
													std::cout << " (Battery Level Request)";
													break;
												case 0x0c:
													std::cout << " (MAC Address and Serial Request)";
													break;
												case 0x0d:
													std::cout << " (Hardware Version Request)";
													break;
												case 0x0e:
													std::cout << " (Firmware Version Request)";
													break;
												case 0x0f:
													std::cout << " (MAC Address Request)";
													break;
												default:
													std::cout << " (Unknown Command " << std::hex << std::setw(2) << std::setfill('0') << unsigned(pkt.buf[1]) << ") ";
												}
											}
										}
										else if (pkt.handle == bt_Handle_NordicRX) // RUUVI_COMMAND
										{
											std::cout << " (Nordic RX)";
											std::cout << Nordic2Console(pkt.buf);
										}
										std::cout << std::endl;
									}
									if (ConnectedThermometerType != ThermometerType::RUUVI)
										GATT_DataPacketEncrypt(SessionKey, pkt); // This always creates a checksum in the last byte of the data, it only encrypts the data if the SessionKey is nonzero
									if (-1 == send(l2cap_socket, &pkt, sizetosend, 0))
									{
										buf[0] = BT_ATT_OP_ERROR_RSP;
										bDownloadInProgress = false;
									}
									else
										WritePacketQueue.pop();
								}
								if ((buf[0] != BT_ATT_OP_ERROR_RSP) && bDownloadInProgress)
								{
									auto bufDataLen = recv(l2cap_socket, buf, sizeof(buf), 0);
									if (bufDataLen > 0)
									{
										if (buf[0] == BT_ATT_OP_READ_RSP)
										{
											GATT_DataPacket* data = (GATT_DataPacket*)&(buf[0]);
											if (ConsoleVerbosity > 1)
											{
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_READ_RSP";
												std::cout << "      Handle: " << std::hex << std::setfill('0') << std::setw(4) << data->handle;
											}
											if (ConsoleVerbosity > 2)
											{
												std::cout << " Value: ";
												for (auto& iterator : data->buf)
													std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
											}
											if (ConsoleVerbosity > 1)
												std::cout << std::endl;
										}
										if (buf[0] == BT_ATT_OP_WRITE_RSP)
										{
											if (ConsoleVerbosity > 1)
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_WRITE_RSP" << std::endl;
										}
										else if (buf[0] == BT_ATT_OP_HANDLE_VAL_NOT)
										{
											GATT_DataPacket *data = (GATT_DataPacket*)&(buf[0]);
											GATT_DataPacketDecrypt(SessionKey, *data); // if SessionKey is zero this does nothing
											if (ConsoleVerbosity > 1)
											{
												std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] <== BT_ATT_OP_HANDLE_VAL_NOT";
												std::cout << " Handle: " << std::hex << std::setfill('0') << std::setw(4) << data->handle;
											}
											if (ConsoleVerbosity > 2)
											{
												std::cout << " Value: ";
												for (auto index = 3; index < bufDataLen; index++)
													std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(buf[index]);
											}
											if (data->handle == bt_Handle_ReturnData) // INTELLI_ROCKS_DATA Govee data packet, this is where the temperature and humidity data is sent from the device
											{
												offset = uint16_t(data->buf[0]) << 8 | uint16_t(data->buf[1]);
												if (offset < 7)	// If offset is 6 or less we are in the last bit of data, and as soon as we decode it we can close the connection.
													bDownloadInProgress = false;
												else if ((offset % 450) < 6) // trick to send a keep-alive every 450 data points, which seems to be about how often the device needs it based on my testing. If I don't send this command at least every 450 data points, the device seems to stop sending data until I send it.
												{
													// Keep-Alive command
													WritePacketQueue.push({ BT_ATT_OP_WRITE_REQ, bt_Handle_RequestData, {0xaa, 0x01} });
												}
												if (ConsoleVerbosity > 1)
													std::cout << " offset: " << std::hex << std::setfill('0') << std::setw(4) << offset;
												for (auto index = std::size_t(2); (index < (bufDataLen - sizeof(uint8_t) - sizeof(uint16_t))) && (offset > 0); index += 3)
												{
													int iTemp = int(data->buf[index]) << 16 | int(data->buf[index + 1]) << 8 | int(data->buf[index + 2]);
													bool bNegative = iTemp & 0x800000;	// check sign bit
													iTemp = iTemp & 0x7ffff;			// mask off sign bit
													double Temperature = float(iTemp) / 10000.0;
													double Humidity = float(iTemp % 1000) / 10.0;
													if (bNegative)						// apply sign bit
														Temperature = -1.0 * Temperature;
													if (ConsoleVerbosity > 1)
													{
														std::cout << " " << std::dec << Temperature;
														std::cout << " " << std::dec << Humidity;
													}
													Govee_Temp localTemp(TimeDownloadStart - (60 * offset--), Temperature, Humidity, TheDevice.GetBattery());
													localTemp.SetModel(ConnectedThermometerType);
													std::queue<Govee_Temp> foo;
													auto ret = GoveeTemperatures.insert(std::pair<bdaddr_t, std::queue<Govee_Temp>>(TheBTAddress, foo));
													ret.first->second.push(localTemp);
													DataPointsRecieved++;
												}
											}
											else if (data->handle == bt_Handle_DeviceData) // INTELLI_ROCKS_DEVICE Govee device command response, this is where the device sends back a response to a command that was sent to it.
											{ 
												if (data->buf[0] == 0xaa) // command response
												{
													switch (data->buf[1])
													{
													case 0x01:
													case 0x0a:
														if (ConsoleVerbosity > 1)
															std::cout << " (Current Measurement: " << std::dec << (float(uint16_t(data->buf[3]) << 8 | uint16_t(data->buf[2])) / 100.0) << " " << (float(uint16_t(data->buf[5]) << 8 | uint16_t(data->buf[4])) / 100.0) << ")";
														break;
													case 0x03:
														if (ConsoleVerbosity > 1)
															std::cout << " (Humidity Alarm: " << std::hex << std::setw(2) << std::setfill('0') << unsigned(data->buf[2]) << ")";
														break;
													case 0x04:
														if (ConsoleVerbosity > 1)
														{
															std::cout << " (Temperature Alarm:";
															std::cout << " Active: " << std::boolalpha << bool(data->buf[2] & 0x01);
															std::cout << " Low Threshold: " << std::dec << int16_t(uint16_t(data->buf[4]) << 8 | uint16_t(data->buf[3])) / 100.0;
															std::cout << " High Threshold: " << std::dec << int16_t(uint16_t(data->buf[6]) << 8 | uint16_t(data->buf[5])) / 100.0;
															std::cout << " Duration: " << std::dec << uint16_t(data->buf[7]) << " minutes";
															std::cout << ")";
														}
														break;
													case 0x06:
														if (ConsoleVerbosity > 1)
															std::cout << " (Humidity Offset: " << std::hex << std::setw(2) << std::setfill('0') << unsigned(data->buf[2]) << ")";
														break;
													case 0x07:
														if (ConsoleVerbosity > 1)
															std::cout << " (Temperature Offset: " << std::hex << std::setw(2) << std::setfill('0') << unsigned(data->buf[2]) << ")";
														break;
													case 0x08:
														TheDevice.SetBattery(data->buf[2]);
														if (ConsoleVerbosity > 1)
															std::cout << " (Battery Level: " << std::dec << unsigned(TheDevice.GetBattery()) << "%)";
														break;
													case 0x0c:
														TheDevice.SetMACAddress(*reinterpret_cast<bdaddr_t*>(data->buf + 2));
														TheDevice.SetSerialNumber(uint32_t(data->buf[10]) << 24 | uint32_t(data->buf[11]) << 16 | uint32_t(data->buf[8]) << 8 | uint32_t(data->buf[9]));
														if (ConsoleVerbosity > 1)
														{
															std::cout << " (MAC Address: " << ba2string(TheDevice.GetMACAddress());
															std::cout << " Serial Number: " << std::dec << TheDevice.GetSerialNumber() << ")";
														}
														break;
													case 0x0d:
														TheDevice.SetHardwareVersion(std::string((char*)data->buf + 2));
														if (ConsoleVerbosity > 1)
															std::cout << " (Hardware: " << TheDevice.GetHardwareVersion() << ")";
														break;
													case 0x0e:
														TheDevice.SetFirmwareVersion(std::string((char*)data->buf + 2));
														if (ConsoleVerbosity > 1)
															std::cout << " (Firmware: " << TheDevice.GetFirmwareVersion() << ")";
														break;
													case 0x0f:
														TheDevice.SetMACAddress(*reinterpret_cast<bdaddr_t*>(data->buf + 2));
														if (ConsoleVerbosity > 1)
															std::cout << " (MAC Address: " << ba2string(TheDevice.GetMACAddress()) << ")";
														break;
													default:
														if (ConsoleVerbosity > 1)
														{
															std::cout << " (Unknown Command " << std::hex << std::setw(2) << std::setfill('0') << unsigned(data->buf[1]) << ") ";
															for (auto& iterator : data->buf)
																std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
														}
														break;
													}
												}
											}
											else if (data->handle == bt_Handle_RequestData) // INTELLI_ROCKS_COMMAND Govee data request response, this is where the device sends back a response to a command that was sent to it.
											{
												if ((data->buf[0] == 0x33 && data->buf[1] == 0x01) && (ConsoleVerbosity > 1))
												{
													uint16_t DataPointsReturned = uint16_t(data->buf[2]) << 8 | uint16_t(data->buf[3]);
													std::cout << " (Data Returned: " << std::dec << DataPointsReturned << ")";
												}
												else if ((data->buf[0] == 0xaa && data->buf[1] == 0x01) && (ConsoleVerbosity > 1))
												{
													std::cout << " (Keep Alive Response)";
													std::cout << " Value: ";
													for (auto& iterator : data->buf)
														std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
												}
												else if ((data->buf[0] == 0xee && data->buf[1] == 0x01) && (ConsoleVerbosity > 1))
												{
													std::cout << " Value: ";
													for (auto& iterator : data->buf)
														std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
													std::cout << " (Possible no data available result)";
													bDownloadInProgress = false;
												}
												else if (ConsoleVerbosity > 1)
												{
													std::cout << " Value: ";
													for (auto& iterator : data->buf)
														std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
												}
											}
											else if (data->handle == bt_Handle_NordicTX) // RUUVI_DATA This is where the ruuvi device sends back the temperature and humidity data.
											{
												if (ConsoleVerbosity > 1)
													std::cout << " (Nordic TX)";
												if (ConsoleVerbosity > 2)
													std::cout << Nordic2Console(data->buf);
												if (data->buf[3] == 0xFF &&
													data->buf[4] == 0xFF &&
													data->buf[5] == 0xFF &&
													data->buf[6] == 0xFF &&
													data->buf[7] == 0xFF &&
													data->buf[8] == 0xFF &&
													data->buf[9] == 0xFF &&
													data->buf[10] == 0xFF)
												{
													bDownloadInProgress = false;
													//bRun = false; //HACK: I want to stop running after a successful ruuvi download, so I will set bRun to true to exit the loop
												}
												else
												{
													Ruuvi_Temp localTemp(data->buf, TheBTAddress);
													if (localTemp.IsValid())
													{
														if (ConsoleVerbosity > 1)
															std::cout << " " << localTemp.WriteConsole(true);
														std::queue<Ruuvi_Temp> foo;
														auto ret = RuuviTemperatures.insert(std::pair<bdaddr_t, std::queue<Ruuvi_Temp>>(TheBTAddress, foo));
														ret.first->second.push(localTemp);
														DataPointsRecieved++;
													}
												}
											}
											if (ConsoleVerbosity > 1)
												std::cout << std::endl;
										}
									}
									else
									{
										if (ConsoleVerbosity > 1)
										{
											std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "]";
											std::cout << " bufDataLen(" << std::dec << bufDataLen << ")";
											if (bufDataLen == 1)
												std::cout << " No Response (0x" << std::hex << std::setfill('0') << std::setw(2) << unsigned(buf[0]) << ")";
											else
												std::cout << " No Response";
											std::cout << " Reading from device." << std::endl;
										}
										bDownloadInProgress = false;
									}
								}
							}
							if (ConsoleVerbosity > 1)
								std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] Closing l2cap_socket" << std::endl;
							close(l2cap_socket);
						}
					}
				}
			}

			if (CreateConnectionResult != 0)
			{
				hci_le_create_conn_cancel(BlueToothDevice_Handle, &TheBTAddress, bt_TimeOut);
				if (ConsoleVerbosity > 1)
					std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] hci_le_create_conn_cancel" << std::endl;
			}
			if (handle != 0)
			{
				hci_disconnect(BlueToothDevice_Handle, handle, HCI_OE_USER_ENDED_CONNECTION, 2000);
				if (ConsoleVerbosity > 1)
					std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] hci_disconnect" << std::endl;
			}
			if (setsockopt(BlueToothDevice_Handle, SOL_HCI, HCI_FILTER, &original_filter, sizeof(original_filter)) < 0)
				std::cerr << "[                   ] " << ConsoleRed << "Error: Could not set socket options: " << strerror(errno) << ConsoleReset << std::endl;
			else if (ConsoleVerbosity > 2)
				std::cout << "[" << getTimeISO8601(true) << "] [" << ba2string(TheBTAddress) << "] Restored original HCI filter" << std::endl;
		}
	}
	// Enable scanning again, so that we can find other devices.
	// This is done whether or not the disable scan command was successful, because if it failed, we still want to try to enable scanning again.
	auto ScanEnableResult = hci_le_set_scan_enable(BlueToothDevice_Handle, 0x01, 0x00, bt_TimeOut);
	if (ScanEnableResult < 0)
		// If the standard scan enable commands fails, try the extended command.
		ScanEnableResult = hci_le_set_ext_scan_enable(BlueToothDevice_Handle, 0x01, 0x00, bt_TimeOut);
	if (ScanEnableResult < 0)
	{
		if (ConsoleVerbosity > 0)
			std::cerr << "[                   ] " << ConsoleRed << "Error: Failed to enable scan: " << strerror(errno) << " (" << errno << ")" << ConsoleReset << std::endl;
	}

	if (DataPointsRecieved == 0)
		TimeDownloadStart = 0;
	if ((DataPointsRecieved > 0) && (TimeDownloadStart != 0))
	{
		if (ConnectedThermometerType == ThermometerType::RUUVI)
		{ 
			auto TimeStart = TimeDownloadStart - ((static_cast<long>(60*5) * DataPointsRecieved)/3);
			std::ostringstream ssOutput;
			if (ConsoleVerbosity > 0)
				ssOutput << "[" << getTimeISO8601(true) << "] ";
			ssOutput << "Download from device: [" << ba2string(TheBTAddress) << "]";
			ssOutput << " " << timeToExcelLocal(TimeStart) << " " << timeToExcelLocal(TimeDownloadStart);
			ssOutput << " (" << std::dec << DataPointsRecieved << ")";
			ssOutput << " " << ThermometerType2String(ConnectedThermometerType);
			if (ConsoleVerbosity > 0)
				std::cout << ssOutput.str() << std::endl;
			else
				std::cerr << ssOutput.str() << std::endl;
		}
		else
		{
			auto TimeStart = TimeDownloadStart - static_cast<long>(60) * DataPointsRecieved;
			auto TimeStop = TimeDownloadStart;
			TimeStart -= static_cast<long>(60) * offset;
			TimeStop -= static_cast<long>(60) * offset;

			std::ostringstream ssOutput;
			if (ConsoleVerbosity > 0)
				ssOutput << "[" << getTimeISO8601(true) << "] ";
			ssOutput << "Download from device: [" << ba2string(TheBTAddress) << "]";
			ssOutput << " " << timeToExcelLocal(TimeStart) << " " << timeToExcelLocal(TimeStop);
			ssOutput << " (" << std::dec << DataPointsRecieved << ")";
			ssOutput << " " << ThermometerType2String(ConnectedThermometerType);
			if (!TheDevice.GetHardwareVersion().empty())
				ssOutput << " HW:" << TheDevice.GetHardwareVersion();
			if (!TheDevice.GetFirmwareVersion().empty())
				ssOutput << " FW:" << TheDevice.GetFirmwareVersion();
			if (TheDevice.GetSerialNumber() != 0)
				ssOutput << " SN:" << std::dec << TheDevice.GetSerialNumber();
			if (ConsoleVerbosity > 0)
				std::cout << ssOutput.str() << std::endl;
			else
				std::cerr << ssOutput.str() << std::endl;
			TimeDownloadStart -= static_cast<long>(60) * offset;
		}
	}
	}
	return(TimeDownloadStart);
}
void BlueZ_HCI_MainLoop(std::string& ControllerAddress, std::set<bdaddr_t>& BT_WhiteList, int& ExitValue, const bool bMonitorLoggingDirectory, const bool HCI_Passive_Scanning)
{
	bt_ListDevices();
	int BlueToothDevice_ID;
	if (ControllerAddress.empty())
		BlueToothDevice_ID = hci_get_route(NULL);
	else
		BlueToothDevice_ID = hci_devid(ControllerAddress.c_str());
	if (BlueToothDevice_ID < 0)
		std::cerr << "[                   ] " << ConsoleRed << "Error: Bluetooth device not found" << ConsoleReset << std::endl;
	else
	{
		if (ConsoleVerbosity > 0)
			std::cout << "[                   ] BlueToothDevice_ID: " << BlueToothDevice_ID << std::endl;

		// 2022-12-26: I came across information tha signal() is bad and I should be using sigaction() instead
		// example of signal() https://www.gnu.org/software/libc/manual/html_node/Basic-Signal-Handling.html#Basic-Signal-Handling
		// example of sigaction() https://www.gnu.org/software/libc/manual/html_node/Sigaction-Function-Example.html
		//struct sigaction new_action, old_action;
		//new_action.sa_handler = SignalHandlerSIGINT;
		//sigemptyset(&new_action.sa_mask);
		//new_action.sa_flags = 0;
		//sigaction(SIGINT, NULL, &old_action);

		int BlueToothDevice_Handle = hci_open_dev(BlueToothDevice_ID);
		if (BlueToothDevice_Handle < 0)
			std::cerr << "[                   ] " << ConsoleRed << "Error: Cannot open device: " << strerror(errno) << ConsoleReset << std::endl;
		else
		{
			// (2023-11-09) I'm resetting, downing, and upping the device in an attempt to have the device always in the same state as if I'd powered off the pi.
			// see this code for source https://kernel.googlesource.com/pub/scm/bluetooth/bluez/+/utils-2.3/tools/hciconfig.c
			// Reset HCI device
			if (ioctl(BlueToothDevice_Handle, HCIDEVRESET, BlueToothDevice_ID) < 0)
			{
				if (ConsoleVerbosity > 0)
					std::cout << "[                   ] " << ConsoleRed << "Error: Reset failed device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << ConsoleReset << std::endl;
				else
					std::cerr << "Error: Reset failed device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << std::endl;
			}
			else
				if (ConsoleVerbosity > 0)
					std::cout << "[                   ] Reset device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << std::endl;

			// Stop HCI device
			if (ioctl(BlueToothDevice_Handle, HCIDEVDOWN, BlueToothDevice_ID) < 0)
			{
				if (ConsoleVerbosity > 0)
					std::cout << "[                   ] " << ConsoleRed << "Error: Cannot down device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << ConsoleReset << std::endl;
				else
					std::cerr << "Error: Cannot down device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << std::endl;
			}
			else
				if (ConsoleVerbosity > 0)
					std::cout << "[                   ] DOWN device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << std::endl;

			// Start HCI device
			if (ioctl(BlueToothDevice_Handle, HCIDEVUP, BlueToothDevice_ID) < 0)
			{
				if (errno == EALREADY)
				{
					if (ConsoleVerbosity > 0)
						std::cout << "[                   ] Already UP device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << std::endl;
					else
						std::cerr << "Already UP device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << std::endl;
				}
				else
					if (ConsoleVerbosity > 0)
						std::cout << "[                   ] " << ConsoleRed << "Error: Cannot init device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << ConsoleReset << std::endl;
					else
						std::cerr << "Error: Cannot init device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << std::endl;
			}
			else
				if (ConsoleVerbosity > 0)
					std::cout << "[                   ] UP device: hci" << BlueToothDevice_ID << ". " << strerror(errno) << "(" << errno << ")" << std::endl;

			int on = 1; // Nonblocking on = 1, off = 0;
			if (ioctl(BlueToothDevice_Handle, FIONBIO, (char*)&on) < 0)
				std::cerr << "[                   ] " << ConsoleRed << "Error: Could set device to non-blocking: " << strerror(errno) << ConsoleReset << std::endl;
			else
			{
				hci_le_set_random_address(BlueToothDevice_Handle, bt_TimeOut);	// 2023-11-29 Added this command to fix problem with Raspberry Pi Zero 2 W Issue #50
				char LocalName[HCI_MAX_NAME_LENGTH] = { 0 };
				hci_read_local_name(BlueToothDevice_Handle, sizeof(LocalName), LocalName, bt_TimeOut);

				// TODO: get controller address and put it in the log. Useful for machines with multiple controllers to verify which is being used
				bdaddr_t TheLocalBlueToothAddress({ 0 });
				hci_read_bd_addr(BlueToothDevice_Handle, &TheLocalBlueToothAddress, bt_TimeOut);
				ControllerAddress = ba2string(TheLocalBlueToothAddress);

				if (ConsoleVerbosity > 0)
				{
					if (!ControllerAddress.empty())
						std::cout << "[" << getTimeISO8601(true) << "] Using Controller Address: " << ControllerAddress << std::endl;
					std::cout << "[" << getTimeISO8601(true) << "] LocalName: " << LocalName << std::endl;
					if (BT_WhiteList.empty())
						std::cout << "[" << getTimeISO8601(true) << "] No BlueTooth Address Filter" << std::endl;
					else
					{
						std::cout << "[" << getTimeISO8601(true) << "] BlueTooth Address Filter:";
						for (auto iter = BT_WhiteList.begin(); iter != BT_WhiteList.end(); iter++)
							std::cout << " [" << ba2string(*iter) << "]";
						std::cout << std::endl;
					}
				}
				else
					if (!ControllerAddress.empty())
						std::cerr << "Using Controller Address: " << ControllerAddress << std::endl;

				auto btRVal = bt_LEScan(BlueToothDevice_Handle, true, BT_WhiteList, HCI_Passive_Scanning);
				if (btRVal < 0)
					ExitValue = EXIT_FAILURE;
				else
				{
					// Save the current HCI filter (Host Controller Interface)
					struct hci_filter original_filter;
					socklen_t olen = sizeof(original_filter);
					if (0 == getsockopt(BlueToothDevice_Handle, SOL_HCI, HCI_FILTER, &original_filter, &olen))
					{
						// Create and set the new filter
						struct hci_filter new_filter;
						hci_filter_clear(&new_filter);
						hci_filter_set_ptype(HCI_EVENT_PKT, &new_filter);
						hci_filter_set_event(EVT_LE_META_EVENT, &new_filter);
						if (setsockopt(BlueToothDevice_Handle, SOL_HCI, HCI_FILTER, &new_filter, sizeof(new_filter)) < 0)
							std::cerr << "[                   ] " << ConsoleRed << "Error: Could not set socket options: " << strerror(errno) << ConsoleReset << std::endl;
						else
						{
							bRun = true;
							time_t TimeLogWrite(0);
							time(&TimeLogWrite);
							time_t TimeSVGWrite(TimeLogWrite); // Initialize this to the current time so that we don't get a false positive on the first loop through if we don't see any advertisments for a while.
							time_t TimeCacheWrite(TimeLogWrite); // Initialize this to the current time so that we don't get a false positive on the first loop through if we don't see any advertisments for a while.
							time_t TimeAdvertisment(TimeLogWrite); // Initialize this to the current time so that we don't get a false positive on the first loop through if we don't see any advertisments for a while.
							while (bRun)
							{
								unsigned char buf[HCI_MAX_EVENT_SIZE];

								// This select() call coming up will sit and wait until until the socket read would return something that's not EAGAIN/EWOULDBLOCK
								// But first we need to set a timeout -- we need to do this every time before we call select()
								struct timeval select_timeout = { 60, 0 };	// 60 second timeout, 0 microseconds
								// and reset the value of check_set, since that's what will tell us what descriptors were ready
								// Set up the file descriptor set that select() will use
								fd_set check_set({ 0 });
								FD_ZERO(&check_set);
								FD_SET(BlueToothDevice_Handle, &check_set);
								// This will block until either a read is ready (i.e. won’t return EWOULDBLOCK) -1 on error, 0 on timeout, otherwise number of FDs changed
								if (0 < select(BlueToothDevice_Handle + 1, &check_set, NULL, NULL, &select_timeout))	// returns number of handles ready to read. 0 or negative indicate other than good data to read.
								{
									// We got data ready to read, check and make sure it's the right descriptor, just as a sanity check (it shouldn't be possible ot get anything else)
									if (FD_ISSET(BlueToothDevice_Handle, &check_set))
									{
										// okay, if we made it this far, we can read our descriptor, and shouldn't get EAGAIN. Ideally, the right way to process this is 'read in a loop
										// until you get EAGAIN and then go back to select()', but worst case is that you don't read everything availableand select() immediately returns, so not
										// a *huge* deal just doing one read and then back to select, here.
										ssize_t bufDataLen = read(BlueToothDevice_Handle, buf, sizeof(buf));
										if (bufDataLen > HCI_MAX_EVENT_SIZE)
											std::cerr << "[                   ] " << ConsoleRed << "Error: bufDataLen (" << bufDataLen << ") > HCI_MAX_EVENT_SIZE (" << HCI_MAX_EVENT_SIZE << ")" << ConsoleReset << std::endl;
										if (bufDataLen > (HCI_EVENT_HDR_SIZE + 1 + LE_ADVERTISING_INFO_SIZE))
										{
											if (ConsoleVerbosity > 4)
												std::cout << "[" << getTimeISO8601(true) << "] Read: " << std::dec << bufDataLen << " Bytes" << std::endl;
											std::ostringstream ConsoleOutLine;
											ConsoleOutLine << "[" << getTimeISO8601(true) << "]" << std::setw(3) << bufDataLen;

											// At this point I should have an HCI Event in buf (hci_event_hdr)
											evt_le_meta_event* meta = (evt_le_meta_event*)(buf + (HCI_EVENT_HDR_SIZE + 1));
											if (meta->subevent == EVT_LE_ADVERTISING_REPORT)
											{
												time(&TimeAdvertisment);
												const le_advertising_info* const info = (le_advertising_info*)(meta->data + 1);
												bool TemperatureInAdvertisment(false);
												char addr[19] = { 0 };
												ba2str(&info->bdaddr, addr);
												ConsoleOutLine << " [" << addr << "]";
												std::string localName;
												if (ConsoleVerbosity > 3)
												{
													ConsoleOutLine << " (bdaddr_type) " << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(info->bdaddr_type);
													ConsoleOutLine << " (evt_type) " << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(info->evt_type);
												}
												if (ConsoleVerbosity > 8)
												{
													std::cout << "[                   ]";
													for (auto index = 0; index < bufDataLen; index++)
														std::cout << " " << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(buf[index]);
													std::cout << std::endl;
													std::cout << "[                   ] ^^ ^^ ^^ ^^ ^^ ^^ ^^ ^^                ^^--> le_advertising_info.length (bytes following)" << std::endl;
													std::cout << "[                   ] |  |  |  |  |  |  |  ^---------------------> le_advertising_info.bdaddr [" << addr << "]" << std::endl;
													std::cout << "[                   ] |  |  |  |  |  |  ^------------------------> le_advertising_info.bdaddr_type = " << (info->bdaddr_type==0x00?"Public Device Address (0x00)":"Random Device Address (0x01)") << std::endl;
													std::cout << "[                   ] |  |  |  |  |  ^---------------------------> le_advertising_info.evt_type = " << (info->evt_type==0x00?"Connectable Undirected Advertising (0x00)":(info->evt_type==0x02?"Scannable Undirected Advertising (0x02)":(info->evt_type==0x04?"Scan Response (0x04)":"Unknown"))) << std::endl;
													std::cout << "[                   ] |  |  |  |  ^------------------------------> Num Reports: " << int(meta->data[0]) << std::endl;
													std::cout << "[                   ] |  |  |  ^---------------------------------> evt_le_meta_event.subevent = " << (meta->subevent==0x02?"LE Advertising Report (0x02)":"Unknown") << std::endl;
													std::cout << "[                   ] |  |  ^------------------------------------> Parameter Total Length: (bytes following)" << std::endl;
													std::cout << "[                   ] |  ^---------------------------------------> hci_event_hdr.plen = EVT_LE_META_EVENT = 3E" << std::endl;
													std::cout << "[                   ] ^------------------------------------------> hci_event_hdr.evt = HCI_EVENT_PKT = 04" << std::endl;
												}
												if (info->length > 0)
												{
													int current_offset = 0;
													bool data_error = false;
													Govee_Temp localGovee;
													Ruuvi_Temp localRuuvi;
													while (!data_error && current_offset < info->length)
													{
														size_t data_len = info->data[current_offset];
														if (data_len + 1 > info->length)
														{
															if (ConsoleVerbosity > 0)
																std::cout << "[" << getTimeISO8601(true) << "] EIR data length is longer than EIR packet length. " << data_len << " + 1 > " << info->length << std::endl;
															data_error = true;
														}
														else
														{
															switch (*(info->data + current_offset + 1))
															{
															case 0x01:	// Flags
																if (ConsoleVerbosity > 2)
																{
																	ConsoleOutLine << " (Flags) ";
																	//for (uint8_t index = 0x80; index > 0; index >> 1)
																	//	ConsoleOutLine << (index & *(info->data + current_offset + 2));
																	//ConsoleOutLine << ((index & *(info->data + current_offset + 2)) ? "1" : "0");
																	if (ConsoleVerbosity > 4)
																	{
																		if (*(info->data + current_offset + 2) & 0x01)
																			ConsoleOutLine << "[LE Limited Discoverable Mode]";
																		if (*(info->data + current_offset + 2) & 0x02)
																			ConsoleOutLine << "[LE General Discoverable Mode]";
																		if (*(info->data + current_offset + 2) & 0x04)
																			ConsoleOutLine << "[LE General Discoverable Mode]";
																		if (*(info->data + current_offset + 2) & 0x08)
																			ConsoleOutLine << "[Simultaneous LE and BR/EDR (Controller)]";
																		if (*(info->data + current_offset + 2) & 0x10)
																			ConsoleOutLine << "[Simultaneous LE and BR/EDR (Host)]";
																		if (*(info->data + current_offset + 2) & 0x20)
																			ConsoleOutLine << "[??]";
																		if (*(info->data + current_offset + 2) & 0x40)
																			ConsoleOutLine << "[??]";
																		if (*(info->data + current_offset + 2) & 0x80)
																			ConsoleOutLine << "[??]";
																	}
																	else
																		for (auto index = 1; index < *(info->data + current_offset); index++)
																			ConsoleOutLine << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int((info->data + current_offset + 1)[index]);
																}
																break;
															case 0x02:	// Incomplete List of 16-bit Service Class UUID
															case 0x03:	// Complete List of 16-bit Service Class UUIDs
																localGovee.SetModel((unsigned short*)(&((info->data + current_offset + 1)[1])));
															case 0x04:	// Incomplete List of 32-bit Service Class UUIDs
															case 0x05:	// Complete List of 32-bit Service Class UUID
															case 0x06:	// Incomplete List of 128-bit Service Class UUIDs
															case 0x07:	// Complete List of 128-bit Service Class UUID
																if (ConsoleVerbosity > 2)
																{
																	ConsoleOutLine << " (UUID) ";
																	bt_uuid_t UUID({ bt_uuid_t::BT_UUID_UNSPEC , 0});
																	if (3 == *(info->data + current_offset))
																		bt_uuid16_create(&UUID, *(uint16_t*)(info->data + current_offset + 2));
																	else if (5 == *(info->data + current_offset))
																		bt_uuid32_create(&UUID, *(uint32_t*)(info->data + current_offset + 2));
																	else if (17 == *(info->data + current_offset))
																		bt_uuid128_create(&UUID, *(uint128_t*)(info->data + current_offset + 2));
																	if (UUID.type == bt_uuid_t::BT_UUID_UNSPEC)
																	{
																		for (auto index = 1; index < *(info->data + current_offset); index++)
																			ConsoleOutLine << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int((info->data + current_offset + 1)[index]);
																	}
																	else
																		ConsoleOutLine << bt_UUID_2_String(&UUID);
																}
																break;
															case 0x08:	// Shortened Local Name
															case 0x09:	// Complete Local Name
																localName.clear();
																for (auto index = 1; index < *(info->data + current_offset); index++)
																	localName.push_back(char((info->data + current_offset + 1)[index]));
																if (String2ThermometerType(localName) != ThermometerType::Unknown)
																	AllThermometers[info->bdaddr] = String2ThermometerType(localName);
																if (AllThermometers.find(info->bdaddr) != AllThermometers.end())
																{
																	if (AllThermometers[info->bdaddr] == ThermometerType::RUUVI)
																		localRuuvi.SetModel(localName);
																	else
																		localGovee.SetModel(localName);
																}
																if (ConsoleVerbosity > 2)
																	ConsoleOutLine << " (Name) " << localName;
																break;
															case 0x0A:	// Tx Power Level
																if (ConsoleVerbosity > 2)
																{
																	ConsoleOutLine << " (Tx Power) ";
																	for (auto index = 1; index < *(info->data + current_offset); index++)
																		ConsoleOutLine << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int((info->data + current_offset + 1)[index]);
																}
																break;
															case 0x16:	// Service Data or Service Data - 16-bit UUID
																if (ConsoleVerbosity > 2)
																{
																	ConsoleOutLine << " (Service Data) ";
																	for (auto index = 1; index < *(info->data + current_offset); index++)
																		ConsoleOutLine << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int((info->data + current_offset + 1)[index]);
																}
																break;
															case 0x19:	// Appearance
																if (ConsoleVerbosity > 2)
																{
																	ConsoleOutLine << " (Appearance) ";
																	for (auto index = 1; index < *(info->data + current_offset); index++)
																		ConsoleOutLine << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int((info->data + current_offset + 1)[index]);
																}
																break;
															case 0xFF:	// Manufacturer Specific Data
																{
																	const uint16_t ManufacturerID(uint16_t((info->data + current_offset + 1)[1]) | uint16_t((info->data + current_offset + 1)[2]) << 8);
																	std::vector<uint8_t> ManufacturerData;
																	for (auto index = 3; index < *(info->data + current_offset); index++)
																		ManufacturerData.push_back((info->data + current_offset + 1)[index]);
																	if (ConsoleVerbosity > 1)
																	{
																		ConsoleOutLine << " (Manu) " << std::setfill('0') << std::hex << std::setw(4) << ManufacturerID << ":";
																		for (auto& Data : ManufacturerData)
																			ConsoleOutLine << std::setw(2) << int(Data);
																	}
																	if (localGovee.GetModel() == ThermometerType::Unknown)
																		if (AllThermometers.find(info->bdaddr) != AllThermometers.end())
																			localGovee.SetModel(AllThermometers[info->bdaddr]);
																	if (localGovee.ReadMSG(ManufacturerID, ManufacturerData))
																	{
																		if (localGovee.GetModel() == ThermometerType::Unknown)
																			if (AllThermometers.find(info->bdaddr) != AllThermometers.end())
																				localGovee.SetModel(AllThermometers[info->bdaddr]);
																		ConsoleOutLine << " " << localGovee.WriteConsole();
																		TemperatureInAdvertisment = localGovee.IsValid();
																		std::queue<Govee_Temp> foo;
																		auto ret = GoveeTemperatures.insert(std::pair<bdaddr_t, std::queue<Govee_Temp>>(info->bdaddr, foo));
																		ret.first->second.push(localGovee);	// puts the measurement in the queue to be written to the log file
																		GoveeDevices[info->bdaddr].SetLastReading(localGovee);
																		GoveeDevices[info->bdaddr].SetMACAddress(info->bdaddr);
																		GoveeDevices[info->bdaddr].SetBDAddrType(info->bdaddr_type);
																		AllThermometers[info->bdaddr] = localGovee.GetModel();
																		UpdateMRTGData(info->bdaddr, localGovee, GoveeMRTGLogs);	// puts the measurement in the fake MRTG data structure
																	}
																	else if (localRuuvi.ReadMSG(ManufacturerID, ManufacturerData))
																	{
																		ConsoleOutLine << " " << localRuuvi.WriteConsole();
																		TemperatureInAdvertisment = localRuuvi.IsValid();
																		std::queue<Ruuvi_Temp> foo;
																		auto ret = RuuviTemperatures.insert(std::pair<bdaddr_t, std::queue<Ruuvi_Temp>>(info->bdaddr, foo));
																		ret.first->second.push(localRuuvi);	// puts the measurement in the queue to be written to the log file
																		RuuviDevices[info->bdaddr].SetLastReading(localRuuvi);
																		RuuviDevices[info->bdaddr].SetMACAddress(info->bdaddr);
																		RuuviDevices[info->bdaddr].SetBDAddrType(info->bdaddr_type);
																		AllThermometers[info->bdaddr] = localRuuvi.GetModel();
																		UpdateMRTGData(info->bdaddr, localRuuvi, RuuviMRTGLogs);	// puts the measurement in the fake MRTG data structure
																	}
																	else if (ConsoleVerbosity > 1)
																		ConsoleOutLine << iBeacon(ManufacturerID, ManufacturerData);
																}
																break;
															default:
																if (((AllThermometers.find(info->bdaddr) != AllThermometers.end()) && (ConsoleVerbosity > 1)) || (ConsoleVerbosity > 2))
																{
																	ConsoleOutLine << " (Other: " << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(*(info->data + current_offset + 1)) << ") ";
																	for (auto index = 1; index < *(info->data + current_offset); index++)
																		ConsoleOutLine << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int((info->data + current_offset + 1)[index]);
																}
															}
															current_offset += data_len + 1;
														}
													}
													switch (info->evt_type)
													{
													case 0x00:	// Connectable Undirected Advertising (0x00)
														if (ConsoleVerbosity > 2)
															ConsoleOutLine << " (Connectable Undirected Advertising)";
														if (GoveeDevices.find(info->bdaddr) != GoveeDevices.end())
															GoveeDevices[info->bdaddr].SetConnectable(true);
														else if (RuuviDevices.find(info->bdaddr) != RuuviDevices.end())
															RuuviDevices[info->bdaddr].SetConnectable(true);
														break;
													case 0x02:	// Scannable Undirected Advertising (0x02)
														if (ConsoleVerbosity > 2)
															ConsoleOutLine << " (Scannable Undirected Advertising)";
														if (GoveeDevices.find(info->bdaddr) != GoveeDevices.end())
															GoveeDevices[info->bdaddr].SetConnectable(false);
														else if (RuuviDevices.find(info->bdaddr) != RuuviDevices.end())
															RuuviDevices[info->bdaddr].SetConnectable(false);
														break;
													case 0x03:	// Non Connectable Undirected Advertising (0x03)
														if (ConsoleVerbosity > 2)
															ConsoleOutLine << " (Non-Connectable Undirected Advertising)";
														break;
													case 0x04:	// Scan Response (0x04)
														if (ConsoleVerbosity > 2)
															ConsoleOutLine << " (Scan Response)";
														break;
													default:
														if (ConsoleVerbosity > 2)
															ConsoleOutLine << ConsoleCyan << " (Unknown Event Type: " << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(info->evt_type) << ")" << ConsoleReset;
													}
												}
												if ((TemperatureInAdvertisment && (ConsoleVerbosity > 0)) || (ConsoleVerbosity > 2))
													std::cout << ConsoleOutLine.str() << std::endl;
												if (info->evt_type == 0x04 && // Scan Response (0x04)
													(DaysBetweenDataDownload > 0) && 
													(AllThermometers.find(info->bdaddr) != AllThermometers.end()) && 
													!LogDirectory.empty())
												{
													time_t LastDownloadTime(0);
													// look up the last download time for this device. If we don't do this, then the device will be downloaded every time we see an advertisment from it, which is not good for battery life.
													if (AllThermometers[info->bdaddr] == ThermometerType::RUUVI)
													{
														if (RuuviDevices.find(info->bdaddr) != RuuviDevices.end())
															LastDownloadTime = RuuviDevices[info->bdaddr].GetLastDownload();
													}
													else
													{
														if (GoveeDevices.find(info->bdaddr) != GoveeDevices.end())
															LastDownloadTime = GoveeDevices[info->bdaddr].GetLastDownload();
													}
													time_t TimeNow(0);
													time(&TimeNow);
													// Don't try to download more often than once a week, because it uses more battery than just the advertisments
													if (difftime(TimeNow, LastDownloadTime) > (60 * 60 * 24 * DaysBetweenDataDownload))
													{
														if (AllThermometers[info->bdaddr] == ThermometerType::RUUVI)
														{
															if (RuuviDevices.find(info->bdaddr) != RuuviDevices.end())
															{
																auto DownloadTime = BlueZ_HCI_ConnectAndDownload(BlueToothDevice_Handle, RuuviDevices[info->bdaddr]);
																if (DownloadTime > 0)
																	RuuviDevices[info->bdaddr].SetLastDownload(DownloadTime);
															}
														}
														else
														{ 
															if (GoveeDevices.find(info->bdaddr) != GoveeDevices.end())
															{
																auto DownloadTime = BlueZ_HCI_ConnectAndDownload(BlueToothDevice_Handle, GoveeDevices[info->bdaddr]);
																if (DownloadTime > 0)
																	GoveeDevices[info->bdaddr].SetLastDownload(DownloadTime);
															}
														}
														if (btRVal < 0)
														{
															bRun = false; // rely on inetd to restart entire process
															ExitValue = EXIT_FAILURE;
														}
													}
												}
											}
											else
											{
												if (ConsoleVerbosity > 3)
												{
													std::cout << "[-------------------]";
													for (auto index = 0; index < bufDataLen; index++)
														std::cout << " " << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << int(buf[index]);
													std::cout << std::endl;
												}
											}
										}
										else if (bRun && (errno == EAGAIN))
										{
											// EAGAIN : Resource temporarily unavailable (may be the same value as EWOULDBLOCK) (POSIX.1-2001).
											std::cerr << ConsoleRed << "Error: " << strerror(errno) << " (" << errno << ")" << ConsoleReset << std::endl;
										}
										else if (errno == EINTR)
										{
											// EINTR : Interrupted function call (POSIX.1-2001); see signal(7).
											std::cerr << ConsoleRed<< "Error: " << strerror(errno) << " (" << errno << ")" << ConsoleReset << std::endl;
											bRun = false;
										}
									}
								}
								time_t TimeNow;
								time(&TimeNow);
								if ((!SVGDirectory.empty()) && (difftime(TimeNow, TimeSVGWrite) > DAY_SAMPLE))
								{
									if (ConsoleVerbosity > 1)
										std::cout << "[" << getTimeISO8601(true) << "] " << std::dec << DAY_SAMPLE << " seconds or more have passed. Writing SVG Files" << std::endl;
									TimeSVGWrite = (TimeNow / DAY_SAMPLE) * DAY_SAMPLE; // hack to try to line up TimeSVGWrite to be on a five minute period
									WriteAllSVG(GoveeMRTGLogs);
									WriteAllSVG(RuuviMRTGLogs);
								}
								if (difftime(TimeNow, TimeLogWrite) > LogFileTime)
								{
									if (ConsoleVerbosity > 1)
										std::cout << "[" << getTimeISO8601(true) << "] " << std::dec << LogFileTime << " seconds or more have passed. Writing LOG Files" << std::endl;
									TimeLogWrite = TimeNow;
									GenerateLogFile(GoveeTemperatures);
									GenerateLogFile(RuuviTemperatures);
									GeneratePersistenceFile(AllThermometers, GoveeDevices, RuuviDevices);
									if (bMonitorLoggingDirectory)
										MonitorLoggedData();
								}
								if (difftime(TimeNow, TimeCacheWrite) > (LogFileTime*5))
								{
									if (ConsoleVerbosity > 1)
										std::cout << "[" << getTimeISO8601(true) << "] " << std::dec << LogFileTime << " seconds or more have passed. Writing Cache Files" << std::endl;
									TimeCacheWrite = TimeNow;
									GenerateCacheFile(GoveeMRTGLogs); // flush FakeMRTG data to cache files
									GenerateCacheFile(RuuviMRTGLogs); // flush FakeMRTG data to cache files
								}
								if (MaxMinutesBetweenBluetoothAdvertisments > 0)
								{
									if (difftime(TimeNow, TimeAdvertisment) > MaxMinutesBetweenBluetoothAdvertisments * 60) // Hack to force scanning restart regularly
									{
										if (ConsoleVerbosity > 0)
											std::cout << "[" << getTimeISO8601(true) << "] ";
										std::cout << "No recent Bluetooth LE Advertisments! (> " << MaxMinutesBetweenBluetoothAdvertisments << " Minutes)" << std::endl;
										btRVal = bt_LEScan(BlueToothDevice_Handle, true, BT_WhiteList, HCI_Passive_Scanning);
										if (btRVal < 0)
										{
											bRun = false;	// rely on inetd to restart entire process
											ExitValue = EXIT_FAILURE;
										}
									}
								}
							}
							setsockopt(BlueToothDevice_Handle, SOL_HCI, HCI_FILTER, &original_filter, sizeof(original_filter));
						}
					}
					btRVal = bt_LEScan(BlueToothDevice_Handle, false, BT_WhiteList, HCI_Passive_Scanning);
				}
			}
			hci_close_dev(BlueToothDevice_Handle);
			GenerateLogFile(GoveeTemperatures); // flush contents of accumulated map to logfiles
			GeneratePersistenceFile(AllThermometers, GoveeDevices, RuuviDevices);
			GenerateLogFile(RuuviTemperatures); // flush contents of accumulated map to logfiles
		}

		if (ConsoleVerbosity > 1)
		{
			// dump contents of accumulated map (should now be empty because all the data was flushed to log files)
			for (auto& it : GoveeTemperatures)
			{
				while (!it.second.empty())
				{
					std::cout << "[" << ba2string(it.first) << "] " << it.second.front().WriteTXT() << std::endl;
					it.second.pop();
				}
			}
		}
	}
}
#endif // _BLUEZ_HCI_
/////////////////////////////////////////////////////////////////////////////
const char * dbus_message_iter_type_to_string(const int type)
{
	switch (type)
	{
	case DBUS_TYPE_INVALID:
		return "Invalid";
	case DBUS_TYPE_VARIANT:
		return "Variant";
	case DBUS_TYPE_ARRAY:
		return "Array";
	case DBUS_TYPE_BYTE:
		return "Byte";
	case DBUS_TYPE_BOOLEAN:
		return "Boolean";
	case DBUS_TYPE_INT16:
		return "Int16";
	case DBUS_TYPE_UINT16:
		return "UInt16";
	case DBUS_TYPE_INT32:
		return "Int32";
	case DBUS_TYPE_UINT32:
		return "UInt32";
	case DBUS_TYPE_INT64:
		return "Int64";
	case DBUS_TYPE_UINT64:
		return "UInt64";
	case DBUS_TYPE_DOUBLE:
		return "Double";
	case DBUS_TYPE_STRING:
		return "String";
	case DBUS_TYPE_OBJECT_PATH:
		return "ObjectPath";
	case DBUS_TYPE_SIGNATURE:
		return "Signature";
	case DBUS_TYPE_STRUCT:
		return "Struct";
	case DBUS_TYPE_DICT_ENTRY:
		return "DictEntry";
	default:
		return "Unknown Type";
	}
}
std::string bluez_bdaddr2DevicePath(const char* adapter_path, const bdaddr_t& dbusBTAddress)
{
	std::ostringstream ssrVal;
	ssrVal << adapter_path << "/dev";
	for (auto i = 5; i >= 0; i--)
		ssrVal << "_" << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << static_cast<int>(dbusBTAddress.b[i]);
	return(ssrVal.str());
}
bdaddr_t bluez_DevicePath2bdaddr(const std::string& DevicePath)
{
	bdaddr_t dbusBTAddress({ 0 });
	const std::regex ModifiedBluetoothAddressRegex("((([[:xdigit:]]{2}_){5}))[[:xdigit:]]{2}");
	std::smatch AddressMatch;
	if (std::regex_search(DevicePath, AddressMatch, ModifiedBluetoothAddressRegex))
	{
		std::string BluetoothAddress = AddressMatch.str();
		std::replace(BluetoothAddress.begin(), BluetoothAddress.end(), '_', ':');
		dbusBTAddress = string2ba(BluetoothAddress);
	}
	return (dbusBTAddress);
}
bool bluez_find_adapters(DBusConnection* dbus_conn, std::map<bdaddr_t, std::string>& AdapterMap)
{
	if (ConsoleVerbosity > 2)
		std::cout << "[                   ] " << __func__ << " \"" << dbus_bus_get_unique_name(dbus_conn) << "\"" << std::endl;
	std::ostringstream ssOutput;
	// Initialize D-Bus error
	DBusError dbus_error;
	dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
	DBusMessage* dbus_msg = dbus_message_new_method_call("org.bluez", "/", "org.freedesktop.DBus.ObjectManager", "GetManagedObjects");
	if (!dbus_msg)
	{
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << "Can't allocate dbus_message_new_method_call: " << __FILE__ << "(" << __LINE__ << ")" << std::endl;
	}
	else
	{
		dbus_error_init(&dbus_error);
		DBusMessage* dbus_reply = dbus_connection_send_with_reply_and_block(dbus_conn, dbus_msg, DBUS_TIMEOUT_USE_DEFAULT, &dbus_error);
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << dbus_message_get_path(dbus_msg) << ": " << dbus_message_get_interface(dbus_msg) << ": " << dbus_message_get_member(dbus_msg);
		dbus_message_unref(dbus_msg);
		if (!dbus_reply)
		{
			if (dbus_error_is_set(&dbus_error))
			{
				ssOutput << ": Error: " << dbus_error.message << " " << __FILE__ << "(" << __LINE__ << ")";
				dbus_error_free(&dbus_error);
			}
			else
				ssOutput << " Can't get bluez managed objects";
		}
		ssOutput << std::endl;
		if (dbus_reply)
		{
			if (dbus_message_get_type(dbus_reply) == DBUS_MESSAGE_TYPE_METHOD_RETURN)
			{
				const std::string dbus_reply_Signature(dbus_message_get_signature(dbus_reply));
				int indent(16);
				if (ConsoleVerbosity > 1)
				{
					ssOutput << "[                   ] " << std::right << std::setw(indent) << "Message Type: " << std::string(dbus_message_type_to_string(dbus_message_get_type(dbus_reply))) << std::endl; // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#gaed63e4c2baaa50d782e8ebb7643def19
					ssOutput << "[                   ] " << std::right << std::setw(indent) << "Signature: " << dbus_reply_Signature << std::endl;
					ssOutput << "[                   ] " << std::right << std::setw(indent) << "Destination: " << std::string(dbus_message_get_destination(dbus_reply)) << std::endl; // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#gaed63e4c2baaa50d782e8ebb7643def19
					ssOutput << "[                   ] " << std::right << std::setw(indent) << "Sender: " << std::string(dbus_message_get_sender(dbus_reply)) << std::endl; // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#gaed63e4c2baaa50d782e8ebb7643def19
					//if (NULL != dbus_message_get_path(dbus_reply)) std::cout << std::right << std::setw(indent) << "Path: " << std::string(dbus_message_get_path(dbus_reply)) << std::endl; // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#ga18adf731bb42d324fe2624407319e4af
					//if (NULL != dbus_message_get_interface(dbus_reply)) std::cout << std::right << std::setw(indent) << "Interface: " << std::string(dbus_message_get_interface(dbus_reply)) << std::endl; // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#ga1ad192bd4538cae556121a71b4e09d42
					//if (NULL != dbus_message_get_member(dbus_reply)) std::cout << std::right << std::setw(indent) << "Member: " << std::string(dbus_message_get_member(dbus_reply)) << std::endl; // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#gaf5c6b705c53db07a5ae2c6b76f230cf9
					//if (NULL != dbus_message_get_container_instance(dbus_reply)) std::cout << std::right << std::setw(indent) << "Container Instance: " << std::string(dbus_message_get_container_instance(dbus_reply)) << std::endl; // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#gaed63e4c2baaa50d782e8ebb7643def19
				}
				if (!dbus_reply_Signature.compare("a{oa{sa{sv}}}"))
				{
					DBusMessageIter root_iter;
					dbus_message_iter_init(dbus_reply, &root_iter);
					do {
						DBusMessageIter array1_iter;
						dbus_message_iter_recurse(&root_iter, &array1_iter);
						do {
							indent += 4;
							DBusMessageIter dict1_iter;
							dbus_message_iter_recurse(&array1_iter, &dict1_iter);
							DBusBasicValue value;
							dbus_message_iter_get_basic(&dict1_iter, &value);
							std::string dict1_object_path(value.str);
							if (ConsoleVerbosity > 1)
								ssOutput << "[                   ] " << std::right << std::setw(indent) << "Object Path: " << dict1_object_path << std::endl;
							dbus_message_iter_next(&dict1_iter);
							DBusMessageIter array2_iter;
							dbus_message_iter_recurse(&dict1_iter, &array2_iter);
							do
							{
								DBusMessageIter dict2_iter;
								dbus_message_iter_recurse(&array2_iter, &dict2_iter);
								dbus_message_iter_get_basic(&dict2_iter, &value);
								std::string dict2_string(value.str);
								if (ConsoleVerbosity > 1)
									ssOutput << "[                   ] " << std::right << std::setw(indent) << "String: " << dict2_string << std::endl;
								if (!dict2_string.compare("org.bluez.Adapter1"))
								{
									indent += 4;
									dbus_message_iter_next(&dict2_iter);
									DBusMessageIter array3_iter;
									dbus_message_iter_recurse(&dict2_iter, &array3_iter);
									do {
										DBusMessageIter dict3_iter;
										dbus_message_iter_recurse(&array3_iter, &dict3_iter);
										dbus_message_iter_get_basic(&dict3_iter, &value);
										std::string dict3_string(value.str);
										if (!dict3_string.compare("Address"))
										{
											dbus_message_iter_next(&dict3_iter);
											if (DBUS_TYPE_VARIANT == dbus_message_iter_get_arg_type(&dict3_iter))
											{
												// recurse into variant to get string
												DBusMessageIter variant_iter;
												dbus_message_iter_recurse(&dict3_iter, &variant_iter);
												if (DBUS_TYPE_STRING == dbus_message_iter_get_arg_type(&variant_iter))
												{
													dbus_message_iter_get_basic(&variant_iter, &value);
													std::string Address(value.str);
													if (ConsoleVerbosity > 1)
														ssOutput << "[                   ] " << std::right << std::setw(indent) << "Address: " << Address << std::endl;
													bdaddr_t localBTAddress(string2ba(Address));
													AdapterMap.insert(std::pair<bdaddr_t, std::string>(localBTAddress, dict1_object_path));
												}
											}
										}
									} while (dbus_message_iter_next(&array3_iter));
									indent -= 4;
								}
							} while (dbus_message_iter_next(&array2_iter));
							indent -= 4;
						} while (dbus_message_iter_next(&array1_iter));
					} while (dbus_message_iter_next(&root_iter));
				}
			}
			dbus_message_unref(dbus_reply);
		}
	}
	for (const auto& [key, value] : AdapterMap)
	{
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << "Host Controller Address: " << ba2string(key) << " BlueZ Adapter Path: " << value << std::endl;
	}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
	return(!AdapterMap.empty());
}
bool bluez_power_on(DBusConnection* dbus_conn, const char* adapter_path, const bool PowerOn = true)
{
	bool rVal(true);
	std::ostringstream ssOutput;
	// This was hacked from looking at https://git.kernel.org/pub/scm/network/connman/connman.git/tree/gdbus/client.c#n667
	// https://www.mankier.com/5/org.bluez.Adapter#Interface-boolean_Powered_%5Breadwrite%5D
	DBusMessage* dbus_msg = dbus_message_new_method_call("org.bluez", adapter_path, "org.freedesktop.DBus.Properties", "Set"); // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#ga98ddc82450d818138ef326a284201ee0
	if (!dbus_msg)
	{
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << "Can't allocate dbus_message_new_method_call: " << __FILE__ << "(" << __LINE__ << ")";
		rVal = false;
	}
	else
	{
		DBusMessageIter iterParameter;
		dbus_message_iter_init_append(dbus_msg, &iterParameter); // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#gaf733047c467ce21f4a53b65a388f1e9d
		const char* adapter = "org.bluez.Adapter1";
		dbus_message_iter_append_basic(&iterParameter, DBUS_TYPE_STRING, &adapter); // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#ga17491f3b75b3203f6fc47dcc2e3b221b
		const char* powered = "Powered";
		dbus_message_iter_append_basic(&iterParameter, DBUS_TYPE_STRING, &powered);
		DBusMessageIter variant;
		dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_VARIANT, DBUS_TYPE_BOOLEAN_AS_STRING, &variant); // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#ga943150f4e87fd8507da224d22c266100
		dbus_bool_t cpTrue = PowerOn ? TRUE : FALSE;
		dbus_message_iter_append_basic(&variant, DBUS_TYPE_BOOLEAN, &cpTrue);
		dbus_message_iter_close_container(&iterParameter, &variant); // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#gaf00482f63d4af88b7851621d1f24087a

		// Initialize D-Bus error
		DBusError dbus_error;
		dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
		DBusMessage* dbus_reply = dbus_connection_send_with_reply_and_block(dbus_conn, dbus_msg, DBUS_TIMEOUT_USE_DEFAULT, &dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#ga8d6431f17a9e53c9446d87c2ba8409f0
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << dbus_message_get_path(dbus_msg) << ": " << dbus_message_get_interface(dbus_msg) << ": " << dbus_message_get_member(dbus_msg) << powered << ": " << std::boolalpha << PowerOn;
		if (!dbus_reply)
		{
			if (dbus_error_is_set(&dbus_error))
			{
				ssOutput << " Error: " << dbus_error.message << " " << __FILE__ << "(" << __LINE__ << ")";
				dbus_error_free(&dbus_error);
				rVal = false;
			}
		}
		else
			dbus_message_unref(dbus_reply);
		dbus_message_unref(dbus_msg);  // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#gab69441efe683918f6a82469c8763f464
	}
	if (ConsoleVerbosity > 1)
		std::cout << ssOutput.str() << std::endl;
	else if (!rVal)
		std::cerr << ssOutput.str() << std::endl;
	return(rVal);
}
bool bluez_filter_le(DBusConnection* dbus_conn, const char* adapter_path, const bool DuplicateData = true, const bool bFilter = true)
{
	bool rVal(true);
	std::ostringstream ssOutput;
	// https://www.mankier.com/5/org.bluez.Adapter#Interface-void_SetDiscoveryFilter(dict_filter)
	// declared as {sv} but really a{sv}
	DBusMessage* dbus_msg = dbus_message_new_method_call("org.bluez", adapter_path, "org.bluez.Adapter1", "SetDiscoveryFilter");
	if (!dbus_msg)
	{
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << "Can't allocate dbus_message_new_method_call: " << __FILE__ << "(" << __LINE__ << ")" << std::endl;
	}
	else
	{
		if (bFilter)
		{
			// build parameter that matches the signature a{sv}
			DBusMessageIter iterParameter;
			dbus_message_iter_init_append(dbus_msg, &iterParameter);
			DBusMessageIter iterArray;
			dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_ARRAY, "{sv}", &iterArray);
			DBusMessageIter iterDict;
			dbus_message_iter_open_container(&iterArray, DBUS_TYPE_DICT_ENTRY, NULL, &iterDict);
			const char* cpTransport = "Transport";
			dbus_message_iter_append_basic(&iterDict, DBUS_TYPE_STRING, &cpTransport);
			DBusMessageIter iterVariant;
			dbus_message_iter_open_container(&iterDict, DBUS_TYPE_VARIANT, DBUS_TYPE_STRING_AS_STRING, &iterVariant);
			const char* cpBTLE = "le";
			dbus_message_iter_append_basic(&iterVariant, DBUS_TYPE_STRING, &cpBTLE);
			dbus_message_iter_close_container(&iterDict, &iterVariant);
			dbus_message_iter_close_container(&iterArray, &iterDict);
			dbus_message_iter_open_container(&iterArray, DBUS_TYPE_DICT_ENTRY, NULL, &iterDict);
			const char* cpDuplicateData = "DuplicateData";
			dbus_message_iter_append_basic(&iterDict, DBUS_TYPE_STRING, &cpDuplicateData);
			dbus_message_iter_open_container(&iterDict, DBUS_TYPE_VARIANT, DBUS_TYPE_BOOLEAN_AS_STRING, &iterVariant);
			dbus_bool_t cpTrue = DuplicateData ? TRUE : FALSE;
			dbus_message_iter_append_basic(&iterVariant, DBUS_TYPE_BOOLEAN, &cpTrue);
			dbus_message_iter_close_container(&iterDict, &iterVariant);
			dbus_message_iter_close_container(&iterArray, &iterDict);
			dbus_message_iter_open_container(&iterArray, DBUS_TYPE_DICT_ENTRY, NULL, &iterDict);
			const char* cpRSSI = "RSSI";
			dbus_message_iter_append_basic(&iterDict, DBUS_TYPE_STRING, &cpRSSI);
			dbus_message_iter_open_container(&iterDict, DBUS_TYPE_VARIANT, DBUS_TYPE_INT16_AS_STRING, &iterVariant);
			dbus_int16_t cpRSSIValue = -100;
			dbus_message_iter_append_basic(&iterVariant, DBUS_TYPE_INT16, &cpRSSIValue);
			dbus_message_iter_close_container(&iterDict, &iterVariant);
			dbus_message_iter_close_container(&iterArray, &iterDict);
			dbus_message_iter_close_container(&iterParameter, &iterArray);
		}
		else
		{
			//dbus_message_append_args(dbus_msg, DBUS_TYPE_ARRAY, "{}", NULL, 0, DBUS_TYPE_INVALID);
			DBusMessageIter iterParameter;
			dbus_message_iter_init_append(dbus_msg, &iterParameter);
			DBusMessageIter iterArray;
			dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_ARRAY, "{}", &iterArray);
			DBusMessageIter iterDict;
			dbus_message_iter_open_container(&iterArray, DBUS_TYPE_DICT_ENTRY, NULL, &iterDict);
			dbus_message_iter_close_container(&iterArray, &iterDict);
			dbus_message_iter_close_container(&iterParameter, &iterArray);
		}
		// Initialize D-Bus error
		DBusError dbus_error;
		dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
		DBusMessage* dbus_reply = dbus_connection_send_with_reply_and_block(dbus_conn, dbus_msg, DBUS_TIMEOUT_INFINITE, &dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#ga8d6431f17a9e53c9446d87c2ba8409f0
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << dbus_message_get_path(dbus_msg) << ": " << dbus_message_get_interface(dbus_msg) << ": " << dbus_message_get_member(dbus_msg);
		if (!dbus_reply)
		{
			if (dbus_error_is_set(&dbus_error))
			{
				ssOutput << " Error: " << dbus_error.message << " " << __FILE__ << "(" << __LINE__ << ")";
				dbus_error_free(&dbus_error);
				rVal = false;
			}
		}
		else
			dbus_message_unref(dbus_reply);
		dbus_message_unref(dbus_msg);
		ssOutput << std::endl;
	}
	if (ConsoleVerbosity > 1)
		std::cout << ssOutput.str();
	else if (!rVal)
		std::cerr << ssOutput.str();
	return(rVal);
}
bool bluez_discovery(DBusConnection* dbus_conn, const char* adapter_path, const bool bStartDiscovery = true)
{
	bool bStarted = false;
	// https://git.kernel.org/pub/scm/bluetooth/bluez.git/tree/doc/adapter-api.txt
	// https://git.kernel.org/pub/scm/bluetooth/bluez.git/tree/doc/org.bluez.Adapter.rst
	// https://www.mankier.com/5/org.bluez.Adapter#Interface-void_StartDiscovery()
	std::ostringstream ssOutput;
	DBusMessage* dbus_msg = dbus_message_new_method_call("org.bluez", adapter_path, "org.bluez.Adapter1", bStartDiscovery ? "StartDiscovery" : "StopDiscovery");
	if (!dbus_msg)
	{
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << "Can't allocate dbus_message_new_method_call: " << __FILE__ << "(" << __LINE__ << ")" << std::endl;
	}
	else
	{
		DBusError dbus_error;
		dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
		DBusMessage* dbus_reply = dbus_connection_send_with_reply_and_block(dbus_conn, dbus_msg, DBUS_TIMEOUT_USE_DEFAULT, &dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#ga8d6431f17a9e53c9446d87c2ba8409f0
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << dbus_message_get_path(dbus_msg) << ": " << dbus_message_get_interface(dbus_msg) << ": " << dbus_message_get_member(dbus_msg);
		if (!dbus_reply)
		{
			if (dbus_error_is_set(&dbus_error))
			{
				ssOutput << ": Error: " << dbus_error.message << " " << __FILE__ << "(" << __LINE__ << ")";
				dbus_error_free(&dbus_error);
			}
		}
		else
		{
			bStarted = bStartDiscovery;
			dbus_message_unref(dbus_reply);
		}
		dbus_message_unref(dbus_msg);
		ssOutput << std::endl;
	}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
	return(bStarted);
}
void bluez_device_connect(DBusConnection* dbus_conn, const char* adapter_path, const bdaddr_t& dbusBTAddress)
{
	// this routine requests bluez connect to the device.
	// I should then watch for a properties changed event ServicesResolved and find the services I want to connect to to download the data in a seperate routine.
	std::ostringstream ssOutput;
	if (ConsoleVerbosity > 2) ssOutput << "[                   ] [" << ba2string(dbusBTAddress) << "] " << adapter_path << " " << __func__ << std::endl;
	const std::string ObjectPathDevice(bluez_bdaddr2DevicePath(adapter_path, dbusBTAddress));
	DBusMessage* dbus_msg = dbus_message_new_method_call("org.bluez", ObjectPathDevice.c_str(), "org.bluez.Device1", "Connect");
	if (!dbus_msg)
	{
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << "Can't allocate dbus_message_new_method_call: " << __FILE__ << "(" << __LINE__ << ")" << std::endl;
	}
	else
	{
		#ifdef BLOCK_ON_CONNECT
		DBusError dbus_error;
		dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
		DBusMessage* dbus_reply = dbus_connection_send_with_reply_and_block(dbus_conn, dbus_msg, DBUS_TIMEOUT_USE_DEFAULT, &dbus_error);
		#else
		dbus_connection_send(dbus_conn, dbus_msg, nullptr);
		#endif // BLOCK_ON_CONNECT
		if (ConsoleVerbosity > 3)
			ssOutput << "[-------------------] " << dbus_message_get_path(dbus_msg) << ": " << dbus_message_get_interface(dbus_msg) << ": " << dbus_message_get_member(dbus_msg) << std::endl;
		dbus_message_unref(dbus_msg);
		#ifdef BLOCK_ON_CONNECT
		if (dbus_reply)
			dbus_message_unref(dbus_reply);
		#endif // BLOCK_ON_CONNECT
	}
	if (ConsoleVerbosity > 1)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
}
void bluez_device_disconnect(DBusConnection* dbus_conn, const char* adapter_path, const bdaddr_t& dbusBTAddress)
{
	std::ostringstream ssOutput;
	if (ConsoleVerbosity > 2) ssOutput << "[                   ] [" << ba2string(dbusBTAddress) << "] " << adapter_path << " " << __func__ << std::endl;

	const std::string ObjectPathDevice(bluez_bdaddr2DevicePath(adapter_path, dbusBTAddress));
	DBusMessage* dbus_msg = dbus_message_new_method_call("org.bluez", ObjectPathDevice.c_str(), "org.bluez.Device1", "Disconnect");
	if (!dbus_msg)
	{
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << "Can't allocate dbus_message_new_method_call: " << __FILE__ << "(" << __LINE__ << ")" << std::endl;
	}
	else
	{
		dbus_connection_send(dbus_conn, dbus_msg, nullptr);
		if (ConsoleVerbosity > 3)
			ssOutput << "[-------------------] " << dbus_message_get_path(dbus_msg) << ": " << dbus_message_get_interface(dbus_msg) << ": " << dbus_message_get_member(dbus_msg) << std::endl;
		dbus_message_unref(dbus_msg);
	}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
}
/*
https://www.mankier.com/5/org.bluez.Device
https://git.kernel.org/pub/scm/bluetooth/bluez.git/tree/doc/org.bluez.GattCharacteristic.rst
https://github.com/Heckie75/govee-h5075-thermo-hygrometer
https://blog.linumiz.com/archives/16279 BlueZ Part 1: Reviving Bluetooth with BlueZ and Zephyr RTOS
https://blog.linumiz.com/archives/16427 BlueZ Part 2: Understanding DBUS – Basic type system – (1)
https://blog.linumiz.com/archives/16468 BlueZ Part 3: Understanding DBUS – Container type system – (2)
https://blog.linumiz.com/archives/16511 BlueZ Part 4: Understanding DBUS – Type system summary – (3)
https://blog.linumiz.com/archives/16537 BlueZ Part 5: Understanding DBUS – Get property – (4)
https://blog.linumiz.com/archives/16556 BlueZ Part 6: Understanding DBUS – Get and Set Property – (5)
https://blog.linumiz.com/archives/16564 BlueZ Part 7: Understanding DBUS – Get and GetAll properties – (6)
https://blog.linumiz.com/archives/16576 BlueZ Part 8: Understanding DBUS – PropertiesChanged – (7)
https://blog.linumiz.com/archives/16584 BlueZ Part 9: Understanding DBUS – Introspectable – (8)

wim@WimPi5:~ $  dbus-send --system --dest=org.bluez --print-reply / org.freedesktop.DBus.ObjectManager.GetManagedObjects
*/
void bluez_enable_notifications(DBusConnection* dbus_conn, const char* adapter_path, const bdaddr_t& dbusBTAddress)
{
	std::ostringstream ssOutput;
	if (ConsoleVerbosity > 2) ssOutput << "[                   ] [" << ba2string(dbusBTAddress) << "] " << adapter_path << " " << __func__ << std::endl;
	auto GoveeDevice = GoveeDevices.find(dbusBTAddress);
	if (GoveeDevice != GoveeDevices.end())
		if (GoveeDevice->second.bluez_Characteristics.size() > 0)
		{
			for (auto& [UUID, Path] : GoveeDevice->second.bluez_Characteristics)
			{
				if (!UUID.compare("494e5445-4c4c-495f-524f-434b535f2011") ||	// Govee Device Characteristic
					!UUID.compare("494e5445-4c4c-495f-524f-434b535f2012") ||	// Govee Command Characteristic
					!UUID.compare("494e5445-4c4c-495f-524f-434b535f2013") ||	// Govee Data Characteristic
					!UUID.compare("00010203-0405-0607-0809-0a0b0c0d2b10") ||	// Govee Authentication Notify Characteristic
					!UUID.compare("02f00000-0000-0000-0000-00000000ff02") ||	// TELINK_OTA Characteristic
					!UUID.compare("6e400003-b5a3-f393-e0a9-e50e24dcca9e"))		// Ruuvi Nordic UART RX Characteristic
				{
					DBusMessage* dbus_msg_enable_notification = dbus_message_new_method_call("org.bluez", Path.c_str(), "org.bluez.GattCharacteristic1", "StartNotify");
					DBusError dbus_error;
					dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
					//DBusMessage* dbus_reply_enable_notification = dbus_connection_send_with_reply_and_block(dbus_conn, dbus_msg_enable_notification, DBUS_TIMEOUT_USE_DEFAULT, &dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#ga8d6431f17a9e53c9446d87c2ba8409f0
					dbus_connection_send(dbus_conn, dbus_msg_enable_notification, nullptr); // https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#gae1cb64f4cf550949b23fd3a756b2f7d0
					if (ConsoleVerbosity > 3)
						ssOutput << "[-------------------] " << UUID << " " << dbus_message_get_path(dbus_msg_enable_notification) << " " << dbus_message_get_interface(dbus_msg_enable_notification) << ": " << dbus_message_get_member(dbus_msg_enable_notification) << std::endl;
					dbus_message_unref(dbus_msg_enable_notification);
				}
			}
		}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
}
bool bluez_Write_TX(DBusConnection* dbus_conn, const char* adapter_path, const bdaddr_t& dbusBTAddress, const bool TX1 = true)
{
	bool rval = false;
	std::ostringstream ssOutput;
	if (ConsoleVerbosity > 2) ssOutput << "[                   ] [" << ba2string(dbusBTAddress) << "] " << adapter_path << (TX1 ? " TX1 " : " TX2 ") << __func__ << std::endl;
	auto GoveeDevice = GoveeDevices.find(dbusBTAddress);
	if (GoveeDevice != GoveeDevices.end())
		if (GoveeDevice->second.bluez_Characteristics.size() > 0)
		{
			auto GoveeDataControl = GoveeDevice->second.bluez_Characteristics.find("00010203-0405-0607-0809-0a0b0c0d2b11");
			if (GoveeDataControl != GoveeDevice->second.bluez_Characteristics.end())
			{
				DBusMessage* dbus_msg_write = dbus_message_new_method_call("org.bluez", GoveeDataControl->second.c_str(), "org.bluez.GattCharacteristic1", "WriteValue");
				DBusMessageIter iterParameter;
				dbus_message_iter_init_append(dbus_msg_write, &iterParameter);
				DBusMessageIter iterArray;
				// build parameter that matches the signature "ay"
				dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_ARRAY, DBUS_TYPE_BYTE_AS_STRING, &iterArray);

				// This is copied from the HCI code to have the buffer set up the same way
				std::array<uint8_t, 20> packet{ 0xe7, 0x01 };
				if (!TX1)
					packet[1] = 0x02;

				// Create a checksum in the last byte by XOR each of the buffer bytes.
				packet.back() = 0;
				for (auto index = std::size_t(0); index < packet.size() - 1; index++)
					packet.back() ^= packet[index];
				packet = encrypt_packet(packet, PreSharedKey);
				for (auto& a : packet)
					dbus_message_iter_append_basic(&iterArray, DBUS_TYPE_BYTE, &a);
				dbus_message_iter_close_container(&iterParameter, &iterArray);
				DBusMessageIter iterArray2;
				dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_ARRAY, "{sv}", &iterArray2);
				DBusMessageIter iterDict;
				dbus_message_iter_open_container(&iterArray2, DBUS_TYPE_DICT_ENTRY, NULL, &iterDict);
				const char* Key = "type";
				dbus_message_iter_append_basic(&iterDict, DBUS_TYPE_STRING, static_cast<void*>(&Key));
				DBusMessageIter iterVariant;
				dbus_message_iter_open_container(&iterDict, DBUS_TYPE_VARIANT, DBUS_TYPE_STRING_AS_STRING, &iterVariant);
				const char* Value = "request";
				dbus_message_iter_append_basic(&iterVariant, DBUS_TYPE_STRING, static_cast<void*>(&Value));
				dbus_message_iter_close_container(&iterDict, &iterVariant);
				dbus_message_iter_close_container(&iterArray2, &iterDict);
				dbus_message_iter_close_container(&iterParameter, &iterArray2);

				DBusError dbus_error;
				dbus_error_init(&dbus_error);
				dbus_connection_send(dbus_conn, dbus_msg_write, nullptr);
				if (ConsoleVerbosity > 3)
				{
					ssOutput << "[                   ] " << dbus_message_get_path(dbus_msg_write) << ": " << dbus_message_get_interface(dbus_msg_write) << ": " << dbus_message_get_member(dbus_msg_write);
					ssOutput << ": " << std::hex;
					packet = decrypt_packet(packet, PreSharedKey);
					for (auto& iterator : packet)
						ssOutput << std::setfill('0') << std::setw(2) << unsigned(iterator);
					ssOutput << std::dec << std::endl;
				}
				dbus_message_unref(dbus_msg_write);
				if (ConsoleVerbosity > 1) ssOutput << "[                   ] [" << ba2string(dbusBTAddress) << "] (" << (TX1?"TX1":"TX2") << ") Written to Characteristic: " << GoveeDataControl->first.c_str() << std::endl;
				rval = true;
			}
		}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
	return(rval);
}
void bluez_Write_Command(DBusConnection* dbus_conn, const char* adapter_path, const bdaddr_t& dbusBTAddress, const uint8_t Command)
{
	std::ostringstream ssOutput;
	if (ConsoleVerbosity > 2) ssOutput << "[" << getTimeISO8601(true) << "] " << __func__ << " " << adapter_path << " " << ba2string(dbusBTAddress) << " " << std::setfill('0') << std::setw(2) << unsigned(Command) << std::endl;
	auto GoveeDevice = GoveeDevices.find(dbusBTAddress);
	if (GoveeDevice != GoveeDevices.end())
		if (GoveeDevice->second.bluez_Characteristics.size() > 0)
		{
			auto GoveeCommand = GoveeDevice->second.bluez_Characteristics.find("494e5445-4c4c-495f-524f-434b535f2011");
			if (GoveeCommand != GoveeDevice->second.bluez_Characteristics.end())
			{
				std::array<uint8_t, 16> SessionKey{ GoveeDevice->second.GetSessionKey() };
				DBusMessage* dbus_msg_write = dbus_message_new_method_call("org.bluez", GoveeCommand->second.c_str(), "org.bluez.GattCharacteristic1", "WriteValue");
				DBusMessageIter iterParameter;
				dbus_message_iter_init_append(dbus_msg_write, &iterParameter);
				DBusMessageIter iterArray;
				// build parameter that matches the signature "ay"
				dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_ARRAY, DBUS_TYPE_BYTE_AS_STRING, &iterArray);
				std::array<uint8_t, 20> buf{ 0xaa, Command };
				// Create a checksum in the last byte by XOR each of the buffer bytes.
				buf.back() = 0;
				for (auto index = std::size_t(0); index < buf.size() - 1; index++)
					buf.back() ^= buf[index];
				buf = encrypt_packet(buf, SessionKey);
				for (auto& a : buf)
					dbus_message_iter_append_basic(&iterArray, DBUS_TYPE_BYTE, &a);
				dbus_message_iter_close_container(&iterParameter, &iterArray);
				DBusMessageIter iterArray2;
				dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_ARRAY, "{sv}", &iterArray2);
				DBusMessageIter iterDict;
				dbus_message_iter_open_container(&iterArray2, DBUS_TYPE_DICT_ENTRY, NULL, &iterDict);
				const char* Key = "type";
				dbus_message_iter_append_basic(&iterDict, DBUS_TYPE_STRING, static_cast<void*>(&Key));
				DBusMessageIter iterVariant;
				dbus_message_iter_open_container(&iterDict, DBUS_TYPE_VARIANT, DBUS_TYPE_STRING_AS_STRING, &iterVariant);
				const char* Value = "request";
				dbus_message_iter_append_basic(&iterVariant, DBUS_TYPE_STRING, static_cast<void*>(&Value));
				dbus_message_iter_close_container(&iterDict, &iterVariant);
				dbus_message_iter_close_container(&iterArray2, &iterDict);
				dbus_message_iter_close_container(&iterParameter, &iterArray2);

				DBusError dbus_error;
				dbus_error_init(&dbus_error);
				dbus_connection_send(dbus_conn, dbus_msg_write, nullptr);
				if (ConsoleVerbosity > 3)
				{
					ssOutput << "[                   ] ";
					ssOutput << dbus_message_get_path(dbus_msg_write) << ": " << dbus_message_get_interface(dbus_msg_write) << ": " << dbus_message_get_member(dbus_msg_write);
					ssOutput << ": " << std::hex;
					buf = decrypt_packet(buf, SessionKey);
					for (auto& iterator : buf)
						ssOutput << std::setfill('0') << std::setw(2) << unsigned(iterator);
					ssOutput << std::endl;
				}
				dbus_message_unref(dbus_msg_write);
				if (ConsoleVerbosity > 2)
				{
					ssOutput << "[                   ] [" << ba2string(dbusBTAddress) << "] ";
					switch (Command)
					{
					case 0x01:
						ssOutput << "(Keep Alive)";
						break;
					case 0x03:
						ssOutput << "(Humidity Alarm Config Request)";
						break;
					case 0x04:
						ssOutput << "(Temperature Alarm Config Request)";
						break;
					case 0x06:
						ssOutput << "(Humidity Offset Request)";
						break;
					case 0x07:
						ssOutput << "(Temperature Offset Request)";
						break;
					case 0x08:
						ssOutput << "(Battery Level Request)";
						break;
					case 0x0c:
						ssOutput << "(MAC Address and Serial Request)";
						break;
					case 0x0d:
						ssOutput << "(Hardware Version Request)";
						break;
					case 0x0e:
						ssOutput << "(Firmware Version Request)";
						break;
					default:
						ssOutput << "(Unknown Command)";
					}
					ssOutput << " Written to Characteristic: " << GoveeCommand->first.c_str();
					ssOutput << std::endl;
				}
			}
		}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
}
void bluez_device_download(DBusConnection* dbus_conn, const char* adapter_path, const bdaddr_t& dbusBTAddress)
{
	std::ostringstream ssOutput;
	if (ConsoleVerbosity > 2) ssOutput << "[                   ] [" << ba2string(dbusBTAddress) << "] " << adapter_path << " " << __func__ << std::endl;
	//                                          ==> Read By Group Type Request, GATT Primary Service Declaration, Handles: 0x000f..0xffff
	//                                          <== Handles: 0x000f..0x001b UUID: 494e5445-4c4c-495f-524f-434b535f4857
	//                                          ==> Read By Type Request, GATT Characteristic Declaration, Handles: 0x000f..0x001b
	//                                          <== Handles: 0x0010..0x0011 Characteristic Properties: 0x1a UUID: 494e5445-4c4c-495f-524f-434b535f2011
	//[                   ] [A4:C1:38:DC:CC:3D] <== Service: 0x1b Characteristic: 0x0011 UUID: 494e5445-4c4c-495f-524f-434b535f2011
	//[                   ] [A4:C1:38:DC:CC:3D] <== Service: 0x1b Characteristic: 0x0015 UUID: 494e5445-4c4c-495f-524f-434b535f2012
	//[                   ] [A4:C1:38:DC:CC:3D] <== Service: 0x1b Characteristic: 0x0019 UUID: 494e5445-4c4c-495f-524f-434b535f2013
	//std::ostringstream ssJunk;
	//ssJunk << bluez_bdaddr2DevicePath(adapter_path, dbusBTAddress) << "/service" << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << 0x1b << "/char" << std::setw(4) << 0x15;
	//const std::string ObjectPathGattCharacteristic(ssJunk.str());

	auto DeviceTypeMap = AllThermometers.find(dbusBTAddress);
	if (DeviceTypeMap != AllThermometers.end())
	{
		if ((DeviceTypeMap->second != ThermometerType::Unknown) && (DeviceTypeMap->second != ThermometerType::RUUVI))
		{
			auto GoveeDevice = GoveeDevices.find(dbusBTAddress);
			if (GoveeDevice != GoveeDevices.end())
				if (GoveeDevice->second.bluez_Characteristics.size() > 0)
				{
					// The Commands are on a different characteristic from the historical data.
					// It appears I can request one response at a time per characteristic
					//bluez_Write_Command(dbus_conn, adapter_path, dbusBTAddress, 0x0e); // Request Firmware Version
					//bluez_Write_Command(dbus_conn, adapter_path, dbusBTAddress, 0x0d); // Request Hardware Version
					//bluez_Write_Command(dbus_conn, adapter_path, dbusBTAddress, 0x08); // Request battery level
					//bluez_Write_Command(dbus_conn, adapter_path, dbusBTAddress, 0x0c); // Request Request MAC address and serial
					//bluez_Write_Command(dbus_conn, adapter_path, dbusBTAddress, 0x07); // Request temperature offset
					//bluez_Write_Command(dbus_conn, adapter_path, dbusBTAddress, 0x06); // Request humidity offset
					//bluez_Write_Command(dbus_conn, adapter_path, dbusBTAddress, 0x04); // Request temperature alarm config
					//bluez_Write_Command(dbus_conn, adapter_path, dbusBTAddress, 0x03); // Request humidity alarm config

					auto GoveeDataControl = GoveeDevice->second.bluez_Characteristics.find("494e5445-4c4c-495f-524f-434b535f2012");
					if (GoveeDataControl != GoveeDevice->second.bluez_Characteristics.end())
					{
						// https://stackoverflow.com/questions/44135462/org-bluez-gattcharacteristic1-writevalue-method
						// https://git.kernel.org/pub/scm/bluetooth/bluez.git/tree/doc/org.bluez.GattCharacteristic.rst
						// parameter should have a signature of aya{sv}
						DBusMessage* dbus_msg_write = dbus_message_new_method_call("org.bluez", GoveeDataControl->second.c_str(), "org.bluez.GattCharacteristic1", "WriteValue");
						DBusMessageIter iterParameter;
						dbus_message_iter_init_append(dbus_msg_write, &iterParameter);
						DBusMessageIter iterArray;
						// build parameter that matches the signature "ay"
						dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_ARRAY, DBUS_TYPE_BYTE_AS_STRING, &iterArray);
						std::array<uint8_t, 20> buf{ 0x33, 0x01 };
						time_t TimeDownloadStart(0);
						time(&TimeDownloadStart);
						TimeDownloadStart = (TimeDownloadStart / 60) * 60; // trick to align time on minute interval
						uint16_t DataPointsToRequest = 0xffff;
						time_t LastDownloadTime = 0;
						auto CurrentDeviceMap = GoveeDevices.find(dbusBTAddress);
						if (CurrentDeviceMap != GoveeDevices.end())
							LastDownloadTime = CurrentDeviceMap->second.GetLastDownload();
						if (((TimeDownloadStart - LastDownloadTime) / 60) < 0xffff)
							DataPointsToRequest = (TimeDownloadStart - LastDownloadTime) / 60;
#ifdef DEBUG
						DataPointsToRequest = 123; // this saves a huge amount of time
#endif // DEBUG
						buf[2] = uint8_t(DataPointsToRequest >> 8);	// high byte of requested start time
						buf[3] = uint8_t(DataPointsToRequest);		// low byte of requested start time
						buf[5] = uint8_t(0x01);						// low byte of requested stop time. buf[4] is high byte of requested stop time, it's already 0.
						// Create a checksum in the last byte by XOR each of the buffer bytes.
						buf.back() = 0;
						for (auto index = std::size_t(0); index < buf.size() - 1; index++)
							buf.back() ^= buf[index];
						std::array<uint8_t, 16> SessionKey{ GoveeDevice->second.GetSessionKey() };
						buf = encrypt_packet(buf, SessionKey);
						for (auto& a : buf)
							dbus_message_iter_append_basic(&iterArray, DBUS_TYPE_BYTE, &a);
						dbus_message_iter_close_container(&iterParameter, &iterArray);
						// https://github.com/szeged/blurz/issues/7
						// https://www.bluez.org/bluez-5-api-introduction-and-porting-guide/
						// https://stackoverflow.com/questions/44135462/org-bluez-gattcharacteristic1-writevalue-method
						// https://stackoverflow.com/questions/70934170/bluez-5-migration-discoverservices-does-not-exist

						// build parameter that matches the signature "a{sv}"
						// https://stackoverflow.com/questions/29973486/d-bus-how-to-create-and-send-a-dict
						DBusMessageIter iterArray2;
						dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_ARRAY, "{sv}", &iterArray2);
						DBusMessageIter iterDict;
						dbus_message_iter_open_container(&iterArray2, DBUS_TYPE_DICT_ENTRY, NULL, &iterDict);
						const char* Key = "type";
						dbus_message_iter_append_basic(&iterDict, DBUS_TYPE_STRING, static_cast<void*>(&Key));
						DBusMessageIter iterVariant;
						dbus_message_iter_open_container(&iterDict, DBUS_TYPE_VARIANT, DBUS_TYPE_STRING_AS_STRING, &iterVariant);
						const char* Value = "request";
						dbus_message_iter_append_basic(&iterVariant, DBUS_TYPE_STRING, static_cast<void*>(&Value));
						dbus_message_iter_close_container(&iterDict, &iterVariant);
						dbus_message_iter_close_container(&iterArray2, &iterDict);
#ifdef WRITEVALUE_OFFSET
						DBusMessageIter iterDict2;
						dbus_message_iter_open_container(&iterArray2, DBUS_TYPE_DICT_ENTRY, NULL, &iterDict2);
						const char* Key = "offset";
						dbus_message_iter_append_basic(&iterDict2, DBUS_TYPE_STRING, static_cast<void*>(&Key));
						DBusMessageIter iterVariant;
						dbus_message_iter_open_container(&iterDict2, DBUS_TYPE_VARIANT, DBUS_TYPE_UINT16_AS_STRING, &iterVariant);
						uint16_t Value = 0;
						dbus_message_iter_append_basic(&iterVariant, DBUS_TYPE_UINT16, static_cast<void*>(&Value));
						dbus_message_iter_close_container(&iterDict2, &iterVariant);
						dbus_message_iter_close_container(&iterArray2, &iterDict2);
#endif // WRITEVALUE_OFFSET
						dbus_message_iter_close_container(&iterParameter, &iterArray2);

						DBusError dbus_error;
						dbus_error_init(&dbus_error);
						dbus_connection_send(dbus_conn, dbus_msg_write, nullptr);
						if (dbus_error_is_set(&dbus_error))
						{
							ssOutput << ": Error: " << dbus_error.message << " " << __FILE__ << "(" << __LINE__ << ")" << std::endl;
							dbus_error_free(&dbus_error);
						}
						if (ConsoleVerbosity > 3)
						{
							ssOutput << "[                   ] " << dbus_message_get_path(dbus_msg_write) << ": " << dbus_message_get_interface(dbus_msg_write) << ": " << dbus_message_get_member(dbus_msg_write);
							ssOutput << ": " << std::hex;
							buf = decrypt_packet(buf, SessionKey);
							for (auto& iterator : buf)
								ssOutput << std::setfill('0') << std::setw(2) << unsigned(iterator);
							ssOutput << std::dec << std::endl;
						}
						dbus_message_unref(dbus_msg_write);

						if (ConsoleVerbosity > 0)
							ssOutput << "[" << getTimeISO8601(true) << "] ";
						ssOutput << "Request Download from device: [" << ba2string(dbusBTAddress) << "]";
						ssOutput << " " << timeToExcelLocal(TimeDownloadStart - (DataPointsToRequest * 60)) << " " << timeToExcelLocal(TimeDownloadStart);
						ssOutput << " (" << std::dec << DataPointsToRequest << ")";
						auto downloadtype = AllThermometers.find(dbusBTAddress);
						if (downloadtype != AllThermometers.end())
							ssOutput << " " << ThermometerType2String(downloadtype->second);
						ssOutput << std::endl;
					}
				}
#ifdef OLD_GET_UUIDS
			const std::string ObjectPathDevice(bluez_bdaddr2DevicePath(adapter_path, dbusBTAddress));
			DBusMessage* dbus_msg_getall_services = dbus_message_new_method_call("org.bluez", ObjectPathDevice.c_str(), "org.freedesktop.DBus.Properties", "Get");
			DBusMessageIter iterParameter;
			dbus_message_iter_init_append(dbus_msg_getall_services, &iterParameter);
			const char* cpDevice = "org.bluez.Device1";
			dbus_message_iter_append_basic(&iterParameter, DBUS_TYPE_STRING, &cpDevice);
			const char* cpServiceData = "UUIDs";
			dbus_message_iter_append_basic(&iterParameter, DBUS_TYPE_STRING, &cpServiceData);
			DBusError dbus_error;
			dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
			DBusMessage* dbus_reply_getall_services = dbus_connection_send_with_reply_and_block(dbus_conn, dbus_msg_getall_services, DBUS_TIMEOUT_USE_DEFAULT, &dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#ga8d6431f17a9e53c9446d87c2ba8409f0
			if (ConsoleVerbosity > 0)
				ssOutput << "[-------------------] ";
			ssOutput << dbus_message_get_path(dbus_msg_getall_services) << ": " << dbus_message_get_interface(dbus_msg_getall_services) << ": " << dbus_message_get_member(dbus_msg_getall_services);
			ssOutput << " " << std::string(cpDevice) << " " << std::string(cpServiceData);
			if (!dbus_reply_getall_services)
			{
				if (dbus_error_is_set(&dbus_error))
				{
					ssOutput << ": Error: " << dbus_error.message << " " << __FILE__ << "(" << __LINE__ << ")" << std::endl;
					dbus_error_free(&dbus_error);
				}
			}
			else
			{
				const std::string dbus_reply_Signature(dbus_message_get_signature(dbus_reply_getall_services));
				ssOutput << ": Reply Signature (" << dbus_reply_Signature << ")" << std::endl;
				/*
					What is returned is a variant with an array of strings, each string being the UUID of a service.
					[2025-02-04T20:51:28] [A4:C1:38:DC:CC:3D] (Temp) 17.9°C (Humidity)  47.8% (Battery) 100% (GVH5174)
					[                   ] bluez_device_connect /org/bluez/hci0 A4:C1:38:DC:CC:3D
					[-------------------] /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D: org.bluez.Device1: Connect
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_PropertiesChanged org.bluez.Device1
					[                   ] [A4:C1:38:DC:CC:3D] Connected: true
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service0008 org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service0008 org.bluez.GattService1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service0008 org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service0008/char0009 org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service0008/char0009 org.bluez.GattCharacteristic1
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 00002a05-0000-1000-8000-00805f9b34fb
					[                   ] [A4:C1:38:DC:CC:3D] Service
					[                   ] [A4:C1:38:DC:CC:3D] Value
					[                   ] [A4:C1:38:DC:CC:3D] Notifying
					[                   ] [A4:C1:38:DC:CC:3D] Flags
					[                   ] [A4:C1:38:DC:CC:3D] MTU
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service0008/char0009 org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service0008/char0009/desc000b org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service0008/char0009/desc000b org.bluez.GattDescriptor1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service0008/char0009/desc000b org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000c org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000c org.bluez.GattService1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000c org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000c/char000d org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000c/char000d org.bluez.GattCharacteristic1
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 00002a50-0000-1000-8000-00805f9b34fb
					[                   ] [A4:C1:38:DC:CC:3D] Service
					[                   ] [A4:C1:38:DC:CC:3D] Value
					[                   ] [A4:C1:38:DC:CC:3D] Flags
					[                   ] [A4:C1:38:DC:CC:3D] MTU
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000c/char000d org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f org.bluez.GattService1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0010 org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0010 org.bluez.GattCharacteristic1
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 494e5445-4c4c-495f-524f-434b535f2011
					[                   ] [A4:C1:38:DC:CC:3D] Service
					[                   ] [A4:C1:38:DC:CC:3D] Value
					[                   ] [A4:C1:38:DC:CC:3D] Notifying
					[                   ] [A4:C1:38:DC:CC:3D] Flags
					[                   ] [A4:C1:38:DC:CC:3D] NotifyAcquired
					[                   ] [A4:C1:38:DC:CC:3D] MTU
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0010 org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0010/desc0012 org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0010/desc0012 org.bluez.GattDescriptor1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0010/desc0012 org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0010/desc0013 org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0010/desc0013 org.bluez.GattDescriptor1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0010/desc0013 org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0014 org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0014 org.bluez.GattCharacteristic1
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 494e5445-4c4c-495f-524f-434b535f2012
					[                   ] [A4:C1:38:DC:CC:3D] Service
					[                   ] [A4:C1:38:DC:CC:3D] Value
					[                   ] [A4:C1:38:DC:CC:3D] Notifying
					[                   ] [A4:C1:38:DC:CC:3D] Flags
					[                   ] [A4:C1:38:DC:CC:3D] NotifyAcquired
					[                   ] [A4:C1:38:DC:CC:3D] MTU
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0014 org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0014/desc0016 org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0014/desc0016 org.bluez.GattDescriptor1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0014/desc0016 org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0014/desc0017 org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0014/desc0017 org.bluez.GattDescriptor1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0014/desc0017 org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0018 org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0018 org.bluez.GattCharacteristic1
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 494e5445-4c4c-495f-524f-434b535f2013
					[                   ] [A4:C1:38:DC:CC:3D] Service
					[                   ] [A4:C1:38:DC:CC:3D] Value
					[                   ] [A4:C1:38:DC:CC:3D] Notifying
					[                   ] [A4:C1:38:DC:CC:3D] Flags
					[                   ] [A4:C1:38:DC:CC:3D] NotifyAcquired
					[                   ] [A4:C1:38:DC:CC:3D] MTU
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0018 org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0018/desc001a org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0018/desc001a org.bluez.GattDescriptor1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0018/desc001a org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0018/desc001b org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0018/desc001b org.bluez.GattDescriptor1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service000f/char0018/desc001b org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service001c org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service001c org.bluez.GattService1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service001c org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service001c/char001d org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service001c/char001d org.bluez.GattCharacteristic1
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 00010203-0405-0607-0809-0a0b0c0d2b12
					[                   ] [A4:C1:38:DC:CC:3D] Service
					[                   ] [A4:C1:38:DC:CC:3D] Value
					[                   ] [A4:C1:38:DC:CC:3D] Flags
					[                   ] [A4:C1:38:DC:CC:3D] WriteAcquired
					[                   ] [A4:C1:38:DC:CC:3D] MTU
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service001c/char001d org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service001c/char001d/desc001f org.freedesktop.DBus.Introspectable
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service001c/char001d/desc001f org.bluez.GattDescriptor1
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_InterfacesAdded /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D/service001c/char001d/desc001f org.freedesktop.DBus.Properties
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_PropertiesChanged org.bluez.Device1
					[                   ] [A4:C1:38:DC:CC:3D] UUIDs: 00001800-0000-1000-8000-00805f9b34fb
					[                   ] [A4:C1:38:DC:CC:3D] UUIDs: 00001801-0000-1000-8000-00805f9b34fb
					[                   ] [A4:C1:38:DC:CC:3D] UUIDs: 0000180a-0000-1000-8000-00805f9b34fb
					[                   ] [A4:C1:38:DC:CC:3D] UUIDs: 00010203-0405-0607-0809-0a0b0c0d1912
					[                   ] [A4:C1:38:DC:CC:3D] UUIDs: 494e5445-4c4c-495f-524f-434b535f4857
					[                   ] [A4:C1:38:DC:CC:3D] ServicesResolved: true
					[                   ] bluez_device_download /org/bluez/hci0 A4:C1:38:DC:CC:3D
					[-------------------] /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D: org.freedesktop.DBus.Properties: Get org.bluez.Device1 UUIDs: Reply Signature (v)
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 00001800-0000-1000-8000-00805f9b34fb
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 00001801-0000-1000-8000-00805f9b34fb
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 0000180a-0000-1000-8000-00805f9b34fb
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 00010203-0405-0607-0809-0a0b0c0d1912
					[                   ] [A4:C1:38:DC:CC:3D] UUID: 494e5445-4c4c-495f-524f-434b535f4857
					[                   ] bluez_device_disconnect /org/bluez/hci0 A4:C1:38:DC:CC:3D
					[-------------------] /org/bluez/hci0/dev_A4_C1_38_DC_CC_3D: org.bluez.Device1: Disconnect
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_PropertiesChanged org.bluez.Device1
					[                   ] [A4:C1:38:DC:CC:3D] Modalias
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_PropertiesChanged org.bluez.Device1
					[                   ] [A4:C1:38:DC:CC:3D] ServicesResolved: false
					[                   ] [A4:C1:38:DC:CC:3D] bluez_dbus_msg_PropertiesChanged org.bluez.Device1
					[                   ] [A4:C1:38:DC:CC:3D] Connected: false
				*/
				DBusMessageIter reply_iter;
				dbus_message_iter_init(dbus_reply_getall_services, &reply_iter);
				if (DBUS_TYPE_VARIANT == dbus_message_iter_get_arg_type(&reply_iter))
				{
					DBusMessageIter variant_iter;
					dbus_message_iter_recurse(&reply_iter, &variant_iter);
					auto type = dbus_message_iter_get_arg_type(&variant_iter);
					switch (type)
					{
					case DBUS_TYPE_STRING:
					{
						const char* str;
						dbus_message_iter_get_basic(&variant_iter, &str);
						ssOutput << " Decoded string: " << str << std::endl;
						break;
					}
					case DBUS_TYPE_INT32:
					{
						int32_t value;
						dbus_message_iter_get_basic(&variant_iter, &value);
						ssOutput << " Decoded int32: " << value << std::endl;
						break;
					}
					case DBUS_TYPE_ARRAY:
					{
						DBusMessageIter array_iter;
						dbus_message_iter_recurse(&variant_iter, &array_iter);
						do
						{
							if (DBUS_TYPE_STRING == dbus_message_iter_get_arg_type(&array_iter))
							{
								const char* str;
								dbus_message_iter_get_basic(&array_iter, &str);
								ssOutput << "[                   ] [" << ba2string(dbusBTAddress) << "] UUID: " << str << std::endl;
							}
							else
								ssOutput << " " << dbus_message_iter_type_to_string(dbus_message_iter_get_arg_type(&array_iter));
						} while (dbus_message_iter_next(&array_iter));
						break;
					}
					// Add more cases as needed for other types
					default:
						ssOutput << " Unsupported variant type: " << dbus_message_iter_type_to_string(type);
						break;
					}
				}
				dbus_message_unref(dbus_reply_getall_services);
			}
			dbus_message_unref(dbus_msg_getall_services);
#endif // OLD_GET_UUIDS
		}
		else if (DeviceTypeMap->second == ThermometerType::RUUVI)
		{
			auto RuuviDevice = RuuviDevices.find(dbusBTAddress);
			if (RuuviDevice != RuuviDevices.end())
			{
				auto NordicUartRX = RuuviDevice->second.bluez_Characteristics.find("6e400002-b5a3-f393-e0a9-e50e24dcca9e");
				if (NordicUartRX != RuuviDevice->second.bluez_Characteristics.end())
				{
					// https://stackoverflow.com/questions/44135462/org-bluez-gattcharacteristic1-writevalue-method
					// https://git.kernel.org/pub/scm/bluetooth/bluez.git/tree/doc/org.bluez.GattCharacteristic.rst
					// parameter should have a signature of aya{sv}
					DBusMessage* dbus_msg_write = dbus_message_new_method_call("org.bluez", NordicUartRX->second.c_str(), "org.bluez.GattCharacteristic1", "WriteValue");
					DBusMessageIter iterParameter;
					dbus_message_iter_init_append(dbus_msg_write, &iterParameter);
					DBusMessageIter iterArray;
					// build parameter that matches the signature "ay"
					dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_ARRAY, DBUS_TYPE_BYTE_AS_STRING, &iterArray);
					std::array<uint8_t, 11> buf{ 0x3A, 0x3A, 0x11 };
					time_t TimeDownloadStart(0);
					time(&TimeDownloadStart);
					time_t TimeDownloadOld(TimeDownloadStart - (3600 * 24 * 10)); // 10 days ago
					uint16_t DataPointsToRequest = 0xffff;
					time_t LastDownloadTime = 0;
					auto CurrentDeviceMap = RuuviDevices.find(dbusBTAddress);
					if (CurrentDeviceMap != RuuviDevices.end())
						if (CurrentDeviceMap->second.GetLastDownload() > TimeDownloadOld)
							TimeDownloadOld = CurrentDeviceMap->second.GetLastDownload();
					buf[3] = (uint8_t)((TimeDownloadStart >> 24U) & 0xFFU); // from re_log_write_timestamp https://github.com/ruuvi/ruuvi.endpoints.c/blob/5a0cf2428d816740b01cb4403b75575eff78b9a3/src/ruuvi_endpoints.c#L126
					buf[4] = (uint8_t)((TimeDownloadStart >> 16U) & 0xFFU);
					buf[5] = (uint8_t)((TimeDownloadStart >> 8U) & 0xFFU);
					buf[6] = (uint8_t)(TimeDownloadStart & 0xFFU);
					buf[7] = (uint8_t)((TimeDownloadOld >> 24U) & 0xFFU);
					buf[8] = (uint8_t)((TimeDownloadOld >> 16U) & 0xFFU);
					buf[9] = (uint8_t)((TimeDownloadOld >> 8U) & 0xFFU);
					buf[10] = (uint8_t)(TimeDownloadOld & 0xFFU);
					for (auto& a : buf)
						dbus_message_iter_append_basic(&iterArray, DBUS_TYPE_BYTE, &a);
					dbus_message_iter_close_container(&iterParameter, &iterArray);
					// https://github.com/szeged/blurz/issues/7
					// https://www.bluez.org/bluez-5-api-introduction-and-porting-guide/
					// https://stackoverflow.com/questions/44135462/org-bluez-gattcharacteristic1-writevalue-method
					// https://stackoverflow.com/questions/70934170/bluez-5-migration-discoverservices-does-not-exist

					// build parameter that matches the signature "a{sv}"
					// https://stackoverflow.com/questions/29973486/d-bus-how-to-create-and-send-a-dict
					DBusMessageIter iterArray2;
					dbus_message_iter_open_container(&iterParameter, DBUS_TYPE_ARRAY, "{sv}", &iterArray2);
					DBusMessageIter iterDict;
					dbus_message_iter_open_container(&iterArray2, DBUS_TYPE_DICT_ENTRY, NULL, &iterDict);
					const char* Key = "type";
					dbus_message_iter_append_basic(&iterDict, DBUS_TYPE_STRING, static_cast<void*>(&Key));
					DBusMessageIter iterVariant;
					dbus_message_iter_open_container(&iterDict, DBUS_TYPE_VARIANT, DBUS_TYPE_STRING_AS_STRING, &iterVariant);
					const char* Value = "request";
					dbus_message_iter_append_basic(&iterVariant, DBUS_TYPE_STRING, static_cast<void*>(&Value));
					dbus_message_iter_close_container(&iterDict, &iterVariant);
					dbus_message_iter_close_container(&iterArray2, &iterDict);

					dbus_message_iter_close_container(&iterParameter, &iterArray2);

					DBusError dbus_error;
					dbus_error_init(&dbus_error);
					dbus_connection_send(dbus_conn, dbus_msg_write, nullptr);
					if (dbus_error_is_set(&dbus_error))
					{
						ssOutput << ": Error: " << dbus_error.message << " " << __FILE__ << "(" << __LINE__ << ")" << std::endl;
						dbus_error_free(&dbus_error);
					}
					if (ConsoleVerbosity > 3)
					{
						ssOutput << "[                   ] " << dbus_message_get_path(dbus_msg_write) << ": " << dbus_message_get_interface(dbus_msg_write) << ": " << dbus_message_get_member(dbus_msg_write);
						ssOutput << ": " << std::hex;
						for (auto& iterator : buf)
							ssOutput << std::setfill('0') << std::setw(2) << unsigned(iterator);
						ssOutput << std::dec << std::endl;
					}
					dbus_message_unref(dbus_msg_write);

					if (ConsoleVerbosity > 0)
						ssOutput << "[" << getTimeISO8601(true) << "] ";
					ssOutput << "Request Download from device: [" << ba2string(dbusBTAddress) << "]";
					ssOutput << " " << timeToExcelLocal(TimeDownloadOld) << " " << timeToExcelLocal(TimeDownloadStart);
					auto downloadtype = AllThermometers.find(dbusBTAddress);
					if (downloadtype != AllThermometers.end())
						ssOutput << " " << ThermometerType2String(downloadtype->second);
					ssOutput << std::endl;
				}
			}
		}
	}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
}
/////////////////////////////////////////////////////////////////////////////
std::string bluez_dbus_msg_iter(DBusMessageIter& array_iter, const bdaddr_t& dbusBTAddress, const std::string & root_object_path, const time_t& TimeNow)
{
	// this should be handling the "a{sv}" portion of the message
	std::ostringstream ssCompleteLine;
	Govee_Temp localTemp;
	Ruuvi_Temp localRuuvi;
	do
	{
		std::ostringstream ssStartLine;
		std::ostringstream ssOutput;
		if (ConsoleVerbosity > 0) ssStartLine << "[" << timeToISO8601(TimeNow, true) << "]";
		if (ConsoleVerbosity > 1) ssStartLine << " [" << ba2string(dbusBTAddress) << "]";
		if (ConsoleVerbosity > 4) ssStartLine << " " << root_object_path;
		if (ConsoleVerbosity > 0) ssStartLine << " ";
		DBusMessageIter dict2_iter;
		dbus_message_iter_recurse(&array_iter, &dict2_iter);
		DBusBasicValue value;
		dbus_message_iter_get_basic(&dict2_iter, &value);
		std::string Key(value.str);
		dbus_message_iter_next(&dict2_iter);
		DBusMessageIter variant_iter;
		dbus_message_iter_recurse(&dict2_iter, &variant_iter);
		auto dbus_message_Type = dbus_message_iter_get_arg_type(&variant_iter);
		if (!Key.compare("RSSI"))
		{
			if (DBUS_TYPE_INT16 == dbus_message_Type)
			{
				dbus_message_iter_get_basic(&variant_iter, &value);
				if (ConsoleVerbosity > 3) ssOutput << " " << Key << ": " << value.i16;
			}
		}
		else if (!Key.compare("ManufacturerData"))
		{
			if (DBUS_TYPE_ARRAY == dbus_message_Type)
			{
				bool bFirstData(true);
				DBusMessageIter array3_iter;
				dbus_message_iter_recurse(&variant_iter, &array3_iter);
				do
				{
					if (DBUS_TYPE_DICT_ENTRY == dbus_message_iter_get_arg_type(&array3_iter))
					{
						DBusMessageIter dict1_iter;
						dbus_message_iter_recurse(&array3_iter, &dict1_iter);
						if (DBUS_TYPE_UINT16 == dbus_message_iter_get_arg_type(&dict1_iter))
						{
							DBusBasicValue value;
							dbus_message_iter_get_basic(&dict1_iter, &value);
							const uint16_t ManufacturerID(value.u16);
							if (ConsoleVerbosity > 5)
							{
								// Total Hack 
								uint16_t BTManufacturer(uint16_t(dbusBTAddress.b[1]) << 8 | uint16_t(dbusBTAddress.b[2]));
								if (BTManufacturer == ManufacturerID)
									ssOutput << "*** Meat Thermometer ***";
							}
							dbus_message_iter_next(&dict1_iter);
							if (DBUS_TYPE_VARIANT == dbus_message_iter_get_arg_type(&dict1_iter))
							{
								DBusMessageIter variant2_iter;
								dbus_message_iter_recurse(&dict1_iter, &variant2_iter);
								if (DBUS_TYPE_ARRAY == dbus_message_iter_get_arg_type(&variant2_iter))
								{
									std::vector<uint8_t> ManufacturerData;
									DBusMessageIter array4_iter;
									dbus_message_iter_recurse(&variant2_iter, &array4_iter);
									do
									{
										if (DBUS_TYPE_BYTE == dbus_message_iter_get_arg_type(&array4_iter))
										{
											dbus_message_iter_get_basic(&array4_iter, &value);
											ManufacturerData.push_back(value.byt);
										}
									} while (dbus_message_iter_next(&array4_iter));
									if (!bFirstData)
									{
										if (ConsoleVerbosity > 2)
											ssOutput << std::endl << "[                   ] [" << ba2string(dbusBTAddress) << "]";
										if (ConsoleVerbosity > 3)
											ssOutput << " " << root_object_path;
									}
									if (ConsoleVerbosity > 2)
									{
										ssOutput << " " << Key << ": " << std::setfill('0') << std::hex << std::setw(4) << ManufacturerID << ":";
										for (auto& Data : ManufacturerData)
											ssOutput << std::setw(2) << int(Data);
									}
									if (ConsoleVerbosity > 4)
									{
										// https://bitbucket.org/bluetooth-SIG/public/src/main/assigned_numbers/company_identifiers/company_identifiers.yaml
										ssOutput << " ";
										if (0x0001 == ManufacturerID)
											ssOutput << "'Nokia Mobile Phones'";
										if (0x0006 == ManufacturerID)
											ssOutput << "'Microsoft'";
										if (0x004c == ManufacturerID)
											ssOutput << "'Apple, Inc.'";
										if (0x058e == ManufacturerID)
											ssOutput << "'Meta Platforms Technologies, LLC'";
										if (0x02E1 == ManufacturerID)
											ssOutput << "'Victron Energy BV'";
										if (0x0499 == ManufacturerID)
											ssOutput << "'Ruuvi Innovations Ltd.'";
									}
									if (localTemp.GetModel() == ThermometerType::Unknown)
									{
										auto foo = AllThermometers.find(dbusBTAddress);
										if (foo != AllThermometers.end())
											localTemp.SetModel(foo->second);
									}
									else
										AllThermometers.insert_or_assign(dbusBTAddress, localTemp.GetModel());
									if (localTemp.ReadMSG(ManufacturerID, ManufacturerData))
									{
										std::queue<Govee_Temp> foo;
										auto ret = GoveeTemperatures.insert(std::pair<bdaddr_t, std::queue<Govee_Temp>>(dbusBTAddress, foo));
										ret.first->second.push(localTemp);	// puts the measurement in the queue to be written to the log file
										UpdateMRTGData(dbusBTAddress, localTemp, GoveeMRTGLogs);	// puts the measurement in the fake MRTG data structure
										if (ConsoleVerbosity > 1)
											ssOutput << " " << localTemp.WriteConsole();
										auto CurrentDeviceMap = GoveeDevices.find(dbusBTAddress);
										if (CurrentDeviceMap == GoveeDevices.end())
										{
											Govee_Device newdevice;
											newdevice.SetMACAddress(dbusBTAddress);
											GoveeDevices.insert(std::make_pair(dbusBTAddress, newdevice));
											CurrentDeviceMap = GoveeDevices.find(dbusBTAddress);
										}
										CurrentDeviceMap->second.SetLastReading(localTemp);
										// initiate connection here if we are set to download data
										if ((DaysBetweenDataDownload > 0) && !LogDirectory.empty())
										{
											time_t LastDownloadTime = 0;
											auto GoveeDevice = GoveeDevices.find(dbusBTAddress);
											if (GoveeDevice != GoveeDevices.end())
												LastDownloadTime = GoveeDevice->second.GetLastDownload();
											// Don't try to download more often than once a week, because it uses more battery than just the advertisments
											if (difftime(TimeNow, LastDownloadTime) > (60 * 60 * 24 * DaysBetweenDataDownload))
											{
												if (GoveeDevice != GoveeDevices.end())
												{
													if (GoveeDevice->second.GetState() == Govee_Device::ConnectionState::Disconnected)
														GoveeDevice->second.NextState();
												}
												else
												{
													Govee_Device newdevice;
													newdevice.SetMACAddress(dbusBTAddress);
													newdevice.NextState();
													GoveeDevices.insert(std::make_pair(dbusBTAddress, newdevice));
												}
												if (ConsoleVerbosity > 3)
													ssOutput << " " << GoveeDevice->second.WriteConsole();
											}
										}
									}
									else if (localRuuvi.ReadMSG(ManufacturerID, ManufacturerData))
									{
										std::queue<Ruuvi_Temp> foo;
										auto ret = RuuviTemperatures.insert(std::pair<bdaddr_t, std::queue<Ruuvi_Temp>>(dbusBTAddress, foo));
										ret.first->second.push(localRuuvi);	// puts the measurement in the queue to be written to the log file
										UpdateMRTGData(dbusBTAddress, localRuuvi, RuuviMRTGLogs);	// puts the measurement in the fake MRTG data structure
										if (ConsoleVerbosity > 1)
											ssOutput << " " << localRuuvi.WriteConsole();
										auto CurrentDeviceMap = RuuviDevices.find(dbusBTAddress);
										if (CurrentDeviceMap == RuuviDevices.end())
										{
											Ruuvi_Device newdevice;
											newdevice.SetMACAddress(dbusBTAddress);
											RuuviDevices.insert(std::make_pair(dbusBTAddress, newdevice));
											CurrentDeviceMap = RuuviDevices.find(dbusBTAddress);
										}
										CurrentDeviceMap->second.SetLastReading(localRuuvi);
										// initiate connection here if we are set to download data
										if ((DaysBetweenDataDownload > 0) && !LogDirectory.empty())
										{
											time_t LastDownloadTime = 0;
											auto RuuviDevice = RuuviDevices.find(dbusBTAddress);
											if (RuuviDevice != RuuviDevices.end())
												LastDownloadTime = RuuviDevice->second.GetLastDownload();
											// Don't try to download more often than once a week, because it uses more battery than just the advertisments
											if (difftime(TimeNow, LastDownloadTime) > (60 * 60 * 24 * DaysBetweenDataDownload))
											{
												if (RuuviDevice != RuuviDevices.end())
												{
													if (RuuviDevice->second.GetState() == Ruuvi_Device::ConnectionState::Disconnected)
														RuuviDevice->second.NextState();
												}
												else
												{
													Ruuvi_Device newdevice;
													newdevice.SetMACAddress(dbusBTAddress);
													newdevice.NextState();
													RuuviDevices.insert(std::make_pair(dbusBTAddress, newdevice));
												}
												if (ConsoleVerbosity > 3)
													ssOutput << " " << RuuviDevice->second.WriteConsole();
											}
										}
									}
								}
							}
						}
					}
					bFirstData = false;
				} while (dbus_message_iter_next(&array3_iter));
			}
		}
		else if (!Key.compare("Address"))
		{
			if ((DBUS_TYPE_STRING == dbus_message_Type) || (DBUS_TYPE_OBJECT_PATH == dbus_message_Type))
			{
				dbus_message_iter_get_basic(&variant_iter, &value);
				if (ConsoleVerbosity > 3)
					ssOutput << " " << Key << ": " << value.str;
				auto existingdevice = GoveeDevices.find(dbusBTAddress);
				if (existingdevice != GoveeDevices.end())
					existingdevice->second.SetMACAddress(string2ba(std::string(value.str)));
				else
				{
					Govee_Device newdevice;
					newdevice.SetMACAddress(string2ba(std::string(value.str)));
					GoveeDevices.insert(std::make_pair(dbusBTAddress, newdevice));
				}
			}
		}
		else if (!Key.compare("Name"))
		{
			if ((DBUS_TYPE_STRING == dbus_message_Type) || (DBUS_TYPE_OBJECT_PATH == dbus_message_Type))
			{
				dbus_message_iter_get_basic(&variant_iter, &value);
				if (ConsoleVerbosity > 3)
					ssOutput << " " << Key << ": " << value.str;
				localTemp.SetModel(std::string(value.str));
				if (localTemp.GetModel() != ThermometerType::Unknown)
					AllThermometers.insert_or_assign(dbusBTAddress, localTemp.GetModel());
				auto existingdevice = GoveeDevices.find(dbusBTAddress);
				if (existingdevice != GoveeDevices.end())
					existingdevice->second.SetName(std::string(value.str));
				else
				{
					Govee_Device newdevice;
					newdevice.SetName(std::string(value.str));
					GoveeDevices.insert(std::make_pair(dbusBTAddress, newdevice));
				}
			}
		}
		else if (!Key.compare("UUID"))
		{
			if ((DBUS_TYPE_STRING == dbus_message_Type) || (DBUS_TYPE_OBJECT_PATH == dbus_message_Type))
			{
				dbus_message_iter_get_basic(&variant_iter, &value);
				std::string UUID(value.str);
				if (ConsoleVerbosity > 3)
					ssOutput << " " << Key << ": " << UUID;
				// These are the UUIDs that will need to be interactred with to download the data, so we need to keep track of them.  
				if (!UUID.compare("494e5445-4c4c-495f-524f-434b535f2011") ||
					!UUID.compare("494e5445-4c4c-495f-524f-434b535f2012") ||
					!UUID.compare("494e5445-4c4c-495f-524f-434b535f2013") ||
					!UUID.compare("00010203-0405-0607-0809-0a0b0c0d2b10") ||
					!UUID.compare("00010203-0405-0607-0809-0a0b0c0d2b11") ||
					!UUID.compare("00010203-0405-0607-0809-0a0b0c0d2b12") ||
					!UUID.compare("02f00000-0000-0000-0000-00000000ff02"))
				{
					auto bzGoveeDevice = GoveeDevices.find(dbusBTAddress);
					if (bzGoveeDevice != GoveeDevices.end())
					{
						bzGoveeDevice->second.bluez_Characteristics.insert_or_assign(UUID, root_object_path);
						if (ConsoleVerbosity > 3)
							ssOutput << " (Inserted)";
					}
				}
				else if (!UUID.compare("6e400002-b5a3-f393-e0a9-e50e24dcca9e") ||
					!UUID.compare("6e400003-b5a3-f393-e0a9-e50e24dcca9e"))
				{
					auto bzRuuviDevice = RuuviDevices.find(dbusBTAddress);
					if (bzRuuviDevice != RuuviDevices.end())
					{
						bzRuuviDevice->second.bluez_Characteristics.insert_or_assign(UUID, root_object_path);
						if (ConsoleVerbosity > 3)
							ssOutput << " (Inserted)";
					}
				}
			}
		}
		else if (!Key.compare("UUIDs"))
		{
			bool bFirstUUID(true);
			DBusMessageIter array3_iter;
			dbus_message_iter_recurse(&variant_iter, &array3_iter);
			do
			{
				if (DBUS_TYPE_STRING == dbus_message_iter_get_arg_type(&array3_iter))
				{
					dbus_message_iter_get_basic(&array3_iter, &value);
					if (!bFirstUUID)
					{
						if (ConsoleVerbosity > 3)
							ssOutput << std::endl << "[                   ] [" << ba2string(dbusBTAddress) << "]";
						if (ConsoleVerbosity > 4)
							ssOutput << " " << root_object_path << " ";
					}
					if (ConsoleVerbosity > 3)
						ssOutput << " " << Key << ": " << value.str;
					localTemp.SetModel(std::string(value.str));
					if (localTemp.GetModel() != ThermometerType::Unknown)
						AllThermometers.insert_or_assign(dbusBTAddress, localTemp.GetModel());
					bFirstUUID = false;
				}
			} while (dbus_message_iter_next(&array3_iter));
		}
		else if (!Key.compare("Connected"))
		{
			if (DBUS_TYPE_BOOLEAN == dbus_message_Type)
			{
				dbus_message_iter_get_basic(&variant_iter, &value);
				if (ConsoleVerbosity > 3) ssOutput << " " << Key << ": " << std::boolalpha << bool(value.bool_val);
				if (false == bool(value.bool_val))
				{
					auto GoveeDevice = GoveeDevices.find(dbusBTAddress);
					if (GoveeDevice != GoveeDevices.end())
					{
						GoveeDevice->second.ResetState();
						auto LastDownloadTime = GoveeDevice->second.GetLastDownload();
						if (LastDownloadTime != 0)
						{
							if (!ssOutput.str().empty())
								ssOutput << std::endl << ssStartLine.str();
							ssOutput << "   Last Download from device: [" << ba2string(dbusBTAddress) << "] " << timeToExcelLocal(LastDownloadTime);;
							auto downloadtype = AllThermometers.find(dbusBTAddress);
							if (downloadtype != AllThermometers.end())
								ssOutput << " " << ThermometerType2String(downloadtype->second);
							if (!GoveeDevice->second.GetHardwareVersion().empty())
								ssOutput << " (HW: " << GoveeDevice->second.GetHardwareVersion() << ")";
							if (!GoveeDevice->second.GetFirmwareVersion().empty())
								ssOutput << " (FW: " << GoveeDevice->second.GetFirmwareVersion() << ")";
							if (GoveeDevice->second.GetSerialNumber() != 0)
								ssOutput << " (SN: " << GoveeDevice->second.GetSerialNumber() << ")";
							if (ConsoleVerbosity > 3)
								ssOutput << " " << GoveeDevice->second.WriteConsole();
							if (ConsoleVerbosity < 1)
								ssOutput << std::endl;
						}
					}
					else
					{
						auto RuuviDevice = RuuviDevices.find(dbusBTAddress);
						if (RuuviDevice != RuuviDevices.end())
						{
							RuuviDevice->second.ResetState();
							auto LastDownloadTime = RuuviDevice->second.GetLastDownload();
							if (LastDownloadTime != 0)
							{
								if (!ssOutput.str().empty())
									ssOutput << std::endl << ssStartLine.str();
								ssOutput << "   Last Download from device: [" << ba2string(dbusBTAddress) << "] " << timeToExcelLocal(LastDownloadTime);;
								auto downloadtype = AllThermometers.find(dbusBTAddress);
								if (downloadtype != AllThermometers.end())
									ssOutput << " " << ThermometerType2String(downloadtype->second);
								if (!RuuviDevice->second.GetHardwareVersion().empty())
									ssOutput << " (HW: " << RuuviDevice->second.GetHardwareVersion() << ")";
								if (!RuuviDevice->second.GetFirmwareVersion().empty())
									ssOutput << " (FW: " << RuuviDevice->second.GetFirmwareVersion() << ")";
								if (RuuviDevice->second.GetSerialNumber() != 0)
									ssOutput << " (SN: " << RuuviDevice->second.GetSerialNumber() << ")";
								if (ConsoleVerbosity > 3)
									ssOutput << " " << RuuviDevice->second.WriteConsole();
								if (ConsoleVerbosity < 1)
									ssOutput << std::endl;
							}
						}
					}
				}
			}
		}
		else if (!Key.compare("ServicesResolved"))
		{
			if (DBUS_TYPE_BOOLEAN == dbus_message_Type)
			{
				dbus_message_iter_get_basic(&variant_iter, &value);
				if (ConsoleVerbosity > 3) ssOutput << " " << Key << ": " << std::boolalpha << bool(value.bool_val);
				if (true == bool(value.bool_val))
				{
					auto GoveeDevice = GoveeDevices.find(dbusBTAddress);
					if (GoveeDevice != GoveeDevices.end())
					{
						if (GoveeDevice->second.bluez_Characteristics.size() >= 3)
							if ((DaysBetweenDataDownload > 0) && !LogDirectory.empty())
								if (AllThermometers.find(dbusBTAddress) != AllThermometers.end())
								{
									auto LastDownloadTime = GoveeDevice->second.GetLastDownload();
									// Don't try to download more often than once a week, because it uses more battery than just the advertisments
									if (difftime(TimeNow, LastDownloadTime) > (60 * 60 * 24 * DaysBetweenDataDownload))
										GoveeDevice->second.NextState();
									else
										GoveeDevice->second.SetState(Govee_Device::ConnectionState::Disconnect);
								}
						if (ConsoleVerbosity > 3)
							ssOutput << " " << GoveeDevice->second.WriteConsole();
					}
					else
					{
						auto RuuviDevice = RuuviDevices.find(dbusBTAddress);
						if (RuuviDevice != RuuviDevices.end())
						{
							if (RuuviDevice->second.bluez_Characteristics.size() >= 2)
								if ((DaysBetweenDataDownload > 0) && !LogDirectory.empty())
									if (AllThermometers.find(dbusBTAddress) != AllThermometers.end())
									{
										auto LastDownloadTime = RuuviDevice->second.GetLastDownload();
										// Don't try to download more often than once a week, because it uses more battery than just the advertisments
										if (difftime(TimeNow, LastDownloadTime) > (60 * 60 * 24 * DaysBetweenDataDownload))
											RuuviDevice->second.NextState();
										else
											RuuviDevice->second.SetState(Ruuvi_Device::ConnectionState::Disconnect);
									}
							if (ConsoleVerbosity > 3)
								ssOutput << " " << RuuviDevice->second.WriteConsole();
						}
					}
				}
			}
		}
		else if (!Key.compare("Value"))
		{
			if (DBUS_TYPE_ARRAY == dbus_message_Type)
			{
				std::vector<uint8_t> ValueData;
				DBusMessageIter array4_iter;
				dbus_message_iter_recurse(&variant_iter, &array4_iter);
				do
				{
					if (DBUS_TYPE_BYTE == dbus_message_iter_get_arg_type(&array4_iter))
					{
						dbus_message_iter_get_basic(&array4_iter, &value);
						ValueData.push_back(value.byt);
					}
				} while (dbus_message_iter_next(&array4_iter));
				if ((ValueData.size() != 20) && (ConsoleVerbosity > 3))
				{
					ssOutput << " " << Key << ": " << std::setfill('0') << std::hex;
					for (auto& Data : ValueData)
						ssOutput << std::setw(2) << int(Data);
					ssOutput << std::dec;
				}
				if (ValueData.size() == 20)
				{
					std::array<uint8_t, 20> packet;
					for (auto index = 0; index < 20; index++)
						packet[index] = ValueData[index];

					int BatteryToRecord = 0;
					auto RecentTemperature = GoveeDevices.find(dbusBTAddress);
					if (RecentTemperature != GoveeDevices.end())
						BatteryToRecord = RecentTemperature->second.GetLastReading().GetBattery();

					auto GoveeDevice = GoveeDevices.find(dbusBTAddress);
					if (GoveeDevice != GoveeDevices.end())
					{
						auto GoveeAuth = GoveeDevice->second.bluez_Characteristics.find("00010203-0405-0607-0809-0a0b0c0d2b10");
						if (GoveeAuth != GoveeDevice->second.bluez_Characteristics.end())
							if (!GoveeAuth->second.compare(root_object_path))
							{
								// decrypt with pre shared key.
								packet = decrypt_packet(packet, PreSharedKey);
								if (ConsoleVerbosity > 3)
								{
									ssOutput << " " << Key << ": " << std::setfill('0') << std::hex;
									for (auto& Data : packet)
										ssOutput << std::setw(2) << int(Data);
									ssOutput << std::dec;
								}
								if ((packet[0] == 0xe7) && (packet[1] == 0x01)) // TX1 was returned with the sesion key
								{
									std::array<uint8_t, 16> SessionKey{ 0 };
									for (auto index = 0; index < 16; index++)
										SessionKey[index] = packet[2 + index];
									GoveeDevice->second.SetSessionKey(SessionKey);
									GoveeDevice->second.NextState();
									if (ConsoleVerbosity > 1)
									{
										ssOutput << " (TX1 Returned)";
										ssOutput << " (SessionKey: ";
										for (auto& iterator : SessionKey)
											ssOutput << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
										ssOutput << ")";
									}
								}
								else if ((packet[0] == 0xe7) && (packet[1] == 0x02)) // TX2 was returned, so we can start downloading the data.
								{
									GoveeDevice->second.NextState();
									if (ConsoleVerbosity > 1)
									{
										ssOutput << " (TX2 Returned: ";
										for (auto& iterator : packet)
											ssOutput << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
										ssOutput << ")";
									}
								}
							}

						auto GoveeCommand = GoveeDevice->second.bluez_Characteristics.find("494e5445-4c4c-495f-524f-434b535f2011");
						if (GoveeCommand != GoveeDevice->second.bluez_Characteristics.end())
							if (!GoveeCommand->second.compare(root_object_path))
							{
								std::array<uint8_t, 16> SessionKey{ GoveeDevice->second.GetSessionKey() };
								packet = decrypt_packet(packet, SessionKey);
								if (ConsoleVerbosity > 3)
								{
									ssOutput << " " << Key << ": " << std::setfill('0') << std::hex;
									for (auto& Data : packet)
										ssOutput << std::setw(2) << int(Data);
									ssOutput << std::dec;
								}
								if (packet[0] == 0xaa) // command response
								{
									switch (packet[1])
									{
									case 0x01:
									case 0x0a:
										if (ConsoleVerbosity > 1)
											std::cout << " (Current Measurement: " << std::dec << (float(uint16_t(packet[3]) << 8 | uint16_t(packet[2])) / 100.0) << " " << (float(uint16_t(packet[5]) << 8 | uint16_t(packet[4])) / 100.0) << ")";
										break;
									case 0x03:
										if (ConsoleVerbosity > 1)
											ssOutput << " (Humidity Alarm: " << std::hex << std::setw(2) << std::setfill('0') << unsigned(packet[2]) << ")";
										break;
									case 0x04:
										if (ConsoleVerbosity > 1)
										{
											std::cout << " (Temperature Alarm:";
											std::cout << " Active: " << std::boolalpha << bool(packet[2] & 0x01);
											std::cout << " Low Threshold: " << std::dec << int16_t(uint16_t(packet[4]) << 8 | uint16_t(packet[3])) / 100.0;
											std::cout << " High Threshold: " << std::dec << int16_t(uint16_t(packet[6]) << 8 | uint16_t(packet[5])) / 100.0;
											std::cout << " Duration: " << std::dec << uint16_t(packet[7]) << " minutes";
											std::cout << ")";
										}										if (ConsoleVerbosity > 1)
										break;
									case 0x06:
										if (ConsoleVerbosity > 1)
											ssOutput << " (Humidity Offset: " << std::hex << std::setw(2) << std::setfill('0') << unsigned(packet[2]) << ")";
										break;
									case 0x07:
										if (ConsoleVerbosity > 1)
											ssOutput << " (Temperature Offset: " << std::hex << std::setw(2) << std::setfill('0') << unsigned(packet[2]) << ")";
										break;
									case 0x08:
										BatteryToRecord = packet[2];
										if (ConsoleVerbosity > 1)
											ssOutput << " (Battery Level: " << std::dec << unsigned(BatteryToRecord) << "%)";
										break;
									case 0x0c:
										GoveeDevice->second.SetMACAddress(*reinterpret_cast<bdaddr_t*>(packet.data() + 2));
										GoveeDevice->second.SetSerialNumber(uint32_t(uint32_t(packet[10]) << 24 | uint32_t(packet[11]) << 16 | uint32_t(packet[8]) << 8 | uint32_t(packet[9])));
										if (ConsoleVerbosity > 1)
										{
											ssOutput << " (MAC Address: " << ba2string(GoveeDevice->second.GetMACAddress());
											ssOutput << " Serial Number: " << std::dec << GoveeDevice->second.GetSerialNumber() << ")";
										}
										break;
									case 0x0d:
										GoveeDevice->second.SetHardwareVersion(std::string((char*)packet.data() + 2));
										if (ConsoleVerbosity > 1)
											ssOutput << " (Hardware: " << GoveeDevice->second.GetHardwareVersion() << ")";
										break;
									case 0x0e:
										GoveeDevice->second.SetFirmwareVersion(std::string((char*)packet.data() + 2));
										if (ConsoleVerbosity > 1)
											ssOutput << " (Firmware: " << GoveeDevice->second.GetFirmwareVersion() << ")";
										break;
									default:
										if (ConsoleVerbosity > 1)
										{
											std::cout << " (Unknown Command " << std::hex << std::setw(2) << std::setfill('0') << unsigned(packet[1]) << ") ";
											for (auto& iterator : packet)
												std::cout << std::hex << std::setfill('0') << std::setw(2) << unsigned(iterator);
										}
										break;
									}
								}
							}

						auto GoveeDataResult = GoveeDevice->second.bluez_Characteristics.find("494e5445-4c4c-495f-524f-434b535f2013");
						if (GoveeDataResult != GoveeDevice->second.bluez_Characteristics.end())
							if (!GoveeDataResult->second.compare(root_object_path))
							{
								std::array<uint8_t, 16> SessionKey{ GoveeDevice->second.GetSessionKey() };
								packet = decrypt_packet(packet, SessionKey);
								if (ConsoleVerbosity > 3)
								{
									ssOutput << " " << Key << ": " << std::setfill('0') << std::hex;
									for (auto& Data : packet)
										ssOutput << std::setw(2) << int(Data);
									ssOutput << std::dec;
								}
								// 1  2  3  4  5  6  7  8  9  10 11 12 13 14 15 16 17 18 19 20
								// 00 45 02 82 fd 02 86 e6 02 86 e6 02 86 e7 02 86 e7 02 86 e7
								auto offset = uint16_t(packet[0]) << 8 | uint16_t(packet[1]);
								if (ConsoleVerbosity > 1)
									ssOutput << " " << ThermometerType2String(AllThermometers.find(dbusBTAddress)->second) << " offset: " << std::hex << std::setfill('0') << std::setw(4) << offset;
								time_t LastReportedTime(0);
								for (auto index = std::size_t(2); ((index < (packet.size() - 3) && (offset > 0))); index += 3)
								{
									int iTemp = int(packet[index]) << 16 | int(packet[index + 1]) << 8 | int(packet[index + 2]);
									bool bNegative = iTemp & 0x800000;	// check sign bit
									iTemp = iTemp & 0x7ffff;			// mask off sign bit
									double Temperature = float(iTemp) / 10000.0;
									double Humidity = float(iTemp % 1000) / 10.0;
									if (bNegative)						// apply sign bit
										Temperature = -1.0 * Temperature;
									if (ConsoleVerbosity > 1)
									{
										ssOutput << " " << std::dec << Temperature;
										ssOutput << " " << std::dec << Humidity;
									}
									Govee_Temp localTemp(TimeNow - (60 * offset--), Temperature, Humidity, BatteryToRecord);
									localTemp.SetModel(AllThermometers.find(dbusBTAddress)->second);
									localTemp.NormalizeTime(Govee_Temp::granularity::minute);
									std::queue<Govee_Temp> foo;
									auto ret = GoveeTemperatures.insert(std::pair<bdaddr_t, std::queue<Govee_Temp>>(dbusBTAddress, foo));
									ret.first->second.push(localTemp);
									LastReportedTime = localTemp.Time;
								}
								if (LastReportedTime != 0)
									GoveeDevice->second.SetLastDownload(LastReportedTime);
								if (offset <= 6)	// If offset is 6 or less we are in the last bit of data, and as soon as we decode it we can close the connection.
									GoveeDevice->second.NextState();
							}

						if (ConsoleVerbosity > 3)
							ssOutput << " " << GoveeDevice->second.WriteConsole();
					}
				}
			}
			else if (ConsoleVerbosity > 2)
				ssOutput << " " << Key;
		}
		else if (!Key.compare("Notifying"))
		{
			if (DBUS_TYPE_BOOLEAN == dbus_message_Type)
			{
				dbus_message_iter_get_basic(&variant_iter, &value);
				if (ConsoleVerbosity > 3) ssOutput << " " << Key << ": " << std::boolalpha << bool(value.bool_val);
				if (true == bool(value.bool_val))
				{
					auto GoveeDevice = GoveeDevices.find(dbusBTAddress);
					if (GoveeDevice != GoveeDevices.end())
					{
						if (GoveeDevice->second.GetState() == Govee_Device::ConnectionState::Notifying)
						{
							if (GoveeDevice->second.IsEncrypted())
							{
								auto NotifyPath = GoveeDevice->second.bluez_Characteristics.find("00010203-0405-0607-0809-0a0b0c0d2b10");
								if (NotifyPath != GoveeDevice->second.bluez_Characteristics.end())
									if (!NotifyPath->second.compare(root_object_path))
										GoveeDevice->second.NextState();
							}
							else
							{
								auto NotifyPath = GoveeDevice->second.bluez_Characteristics.find("494e5445-4c4c-495f-524f-434b535f2013");
								if (NotifyPath != GoveeDevice->second.bluez_Characteristics.end())
									if (!NotifyPath->second.compare(root_object_path))
										GoveeDevice->second.NextState();
							}
						}
						if (ConsoleVerbosity > 3) ssOutput << " " << GoveeDevice->second.WriteConsole();
					}
				}
			}
		}
		else if (ConsoleVerbosity > 3)
		ssOutput << " " << Key;
		if ((ConsoleVerbosity > 0) && (!ssOutput.str().empty()))
			ssOutput << std::endl;
		if (!ssOutput.str().empty())
			ssCompleteLine << ssStartLine.str() << ssOutput.str();
	} while (dbus_message_iter_next(&array_iter));
	return(ssCompleteLine.str());
}
void bluez_dbus_FindExistingDevices(DBusConnection* dbus_conn, const std::set<bdaddr_t>& BT_WhiteList)
{
	// This function is mainly useful after a rapid restart of the program. BlueZ keeps around information on devices for three minutes after scanning has been stopped.
	std::ostringstream ssOutput;
	time_t TimeNow(0);
	time(&TimeNow);
	DBusMessage* dbus_msg = dbus_message_new_method_call("org.bluez", "/", "org.freedesktop.DBus.ObjectManager", "GetManagedObjects");
	if (dbus_msg)
	{
		// Initialize D-Bus error
		DBusError dbus_error;
		dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
		DBusMessage* dbus_reply = dbus_connection_send_with_reply_and_block(dbus_conn, dbus_msg, DBUS_TIMEOUT_USE_DEFAULT, &dbus_error);
		if (ConsoleVerbosity > 0)
			ssOutput << "[                   ] ";
		ssOutput << dbus_message_get_path(dbus_msg) << ": " << dbus_message_get_interface(dbus_msg) << ": " << dbus_message_get_member(dbus_msg) << std::endl;
		dbus_message_unref(dbus_msg);
		if (dbus_reply)
		{
			if (dbus_message_get_type(dbus_reply) == DBUS_MESSAGE_TYPE_METHOD_RETURN)
			{
				const std::string dbus_reply_Signature(dbus_message_get_signature(dbus_reply));
				int indent(16);
				if (!dbus_reply_Signature.compare("a{oa{sa{sv}}}"))
				{
					DBusMessageIter root_iter;
					dbus_message_iter_init(dbus_reply, &root_iter);
					do {
						DBusMessageIter array1_iter;
						dbus_message_iter_recurse(&root_iter, &array1_iter);
						do {
							indent += 4;
							DBusMessageIter dict1_iter;
							dbus_message_iter_recurse(&array1_iter, &dict1_iter);
							DBusBasicValue value;
							dbus_message_iter_get_basic(&dict1_iter, &value);
							std::string dict1_object_path(value.str);
							dbus_message_iter_next(&dict1_iter);
							DBusMessageIter array2_iter;
							dbus_message_iter_recurse(&dict1_iter, &array2_iter);
							do
							{
								DBusMessageIter dict2_iter;
								dbus_message_iter_recurse(&array2_iter, &dict2_iter);
								dbus_message_iter_get_basic(&dict2_iter, &value);
								std::string dict2_string(value.str);
								if (!dict2_string.compare("org.bluez.Device1"))
								{
									if (ConsoleVerbosity > 1)
										ssOutput << "[" << getTimeISO8601(true) << "] " << std::right << std::setw(indent) << "Object Path: " << dict1_object_path << std::endl;
									dbus_message_iter_next(&dict2_iter);
									DBusMessageIter array3_iter;
									dbus_message_iter_recurse(&dict2_iter, &array3_iter);
									bdaddr_t localBTAddress({ 0 });
									const std::regex ModifiedBluetoothAddressRegex("((([[:xdigit:]]{2}_){5}))[[:xdigit:]]{2}");
									std::smatch AddressMatch;
									if (std::regex_search(dict1_object_path, AddressMatch, ModifiedBluetoothAddressRegex))
									{
										std::string BluetoothAddress(AddressMatch.str());
										std::replace(BluetoothAddress.begin(), BluetoothAddress.end(), '_', ':');
										localBTAddress = string2ba(BluetoothAddress);
									}
									auto BT_AddressInWhitelist = BT_WhiteList.find(localBTAddress);
									if (BT_WhiteList.empty() || (BT_AddressInWhitelist != BT_WhiteList.end()))
										ssOutput << bluez_dbus_msg_iter(array3_iter, localBTAddress, dict1_object_path, TimeNow);
								}
							} while (dbus_message_iter_next(&array2_iter));
							indent -= 4;
						} while (dbus_message_iter_next(&array1_iter));
					} while (dbus_message_iter_next(&root_iter));
				}
			}
			dbus_message_unref(dbus_reply);
		}
	}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
}
void bluez_dbus_RemoveKnownDevices(DBusConnection* dbus_conn, const char* adapter_path, const std::map<bdaddr_t, ThermometerType> & KnownDevices)
{
	// This link helped figure out how to remove a device
	// https://www.linumiz.com/bluetooth-removedevice-to-remove-the-device/
	// https://www.mankier.com/5/org.bluez.Adapter#Interface-void_RemoveDevice(object_device)
	std::ostringstream ssOutput;
	std::queue<std::string> ObjectsToDelete;
	DBusMessage* dbus_msg = dbus_message_new_method_call("org.bluez", "/", "org.freedesktop.DBus.ObjectManager", "GetManagedObjects");
	if (dbus_msg)
	{
		// Initialize D-Bus error
		DBusError dbus_error;
		dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
		DBusMessage* dbus_reply = dbus_connection_send_with_reply_and_block(dbus_conn, dbus_msg, DBUS_TIMEOUT_USE_DEFAULT, &dbus_error);
		if (dbus_msg)
			dbus_message_unref(dbus_msg);
		if (dbus_reply)
		{
			if (dbus_message_get_type(dbus_reply) == DBUS_MESSAGE_TYPE_METHOD_RETURN)
			{
				const std::string dbus_reply_Signature(dbus_message_get_signature(dbus_reply));
				int indent(16);
				if (!dbus_reply_Signature.compare("a{oa{sa{sv}}}"))
				{
					DBusMessageIter root_iter;
					dbus_message_iter_init(dbus_reply, &root_iter);
					do {
						DBusMessageIter array1_iter;
						dbus_message_iter_recurse(&root_iter, &array1_iter);
						do {
							indent += 4;
							DBusMessageIter dict1_iter;
							dbus_message_iter_recurse(&array1_iter, &dict1_iter);
							DBusBasicValue value;
							dbus_message_iter_get_basic(&dict1_iter, &value);
							std::string dict1_object_path(value.str);
							dbus_message_iter_next(&dict1_iter);
							DBusMessageIter array2_iter;
							dbus_message_iter_recurse(&dict1_iter, &array2_iter);
							do
							{
								DBusMessageIter dict2_iter;
								dbus_message_iter_recurse(&array2_iter, &dict2_iter);
								dbus_message_iter_get_basic(&dict2_iter, &value);
								std::string dict2_string(value.str);
								if (!dict2_string.compare("org.bluez.Device1"))
								{
									dbus_message_iter_next(&dict2_iter);
									DBusMessageIter array3_iter;
									dbus_message_iter_recurse(&dict2_iter, &array3_iter);
									const std::regex ModifiedBluetoothAddressRegex("((([[:xdigit:]]{2}_){5}))[[:xdigit:]]{2}");
									std::smatch AddressMatch;
									if (std::regex_search(dict1_object_path, AddressMatch, ModifiedBluetoothAddressRegex))
									{
										std::string BluetoothAddress(AddressMatch.str());
										std::replace(BluetoothAddress.begin(), BluetoothAddress.end(), '_', ':');
										bdaddr_t localBTAddress(string2ba(BluetoothAddress));
										auto BT_Device = KnownDevices.find(localBTAddress);
										if (BT_Device != KnownDevices.end())
											ObjectsToDelete.push(dict1_object_path);
									}
								}
							} while (dbus_message_iter_next(&array2_iter));
							indent -= 4;
						} while (dbus_message_iter_next(&array1_iter));
					} while (dbus_message_iter_next(&root_iter));
				}
			}
			if (dbus_reply)
				dbus_message_unref(dbus_reply);
		}
		dbus_error_free(&dbus_error);
	}
	while (!ObjectsToDelete.empty())
	{
		dbus_msg = dbus_message_new_method_call("org.bluez", adapter_path, "org.bluez.Adapter1", "RemoveDevice");
		if (dbus_msg)
		{
			DBusMessageIter iterParameter;
			dbus_message_iter_init_append(dbus_msg, &iterParameter); // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#gaf733047c467ce21f4a53b65a388f1e9d
			const char* Object = ObjectsToDelete.front().c_str();
			dbus_message_iter_append_basic(&iterParameter, DBUS_TYPE_OBJECT_PATH, &Object); // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#ga17491f3b75b3203f6fc47dcc2e3b221b
			// Initialize D-Bus error
			DBusError dbus_error;
			dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
			DBusMessage* dbus_reply = dbus_connection_send_with_reply_and_block(dbus_conn, dbus_msg, DBUS_TIMEOUT_USE_DEFAULT, &dbus_error);
			if (ConsoleVerbosity > 0)
				ssOutput << "[                   ] ";
			ssOutput << dbus_message_get_path(dbus_msg) << ": " << dbus_message_get_interface(dbus_msg) << ": " << dbus_message_get_member(dbus_msg) << " " << ObjectsToDelete.front();
			if (dbus_error_is_set(&dbus_error))
			{
				std::string error(dbus_error.message);
				for (auto pos = error.find('\r'); pos != std::string::npos; pos = error.find('\r'))
					error.erase(pos, 1);
				for (auto pos = error.find('\n'); pos != std::string::npos; pos = error.find('\n'))
					error.erase(pos, 1);
				ssOutput << " (" << error << ")";
			}
			ssOutput << std::endl;
			dbus_error_free(&dbus_error);
			if (dbus_reply)
				dbus_message_unref(dbus_reply);
			if (dbus_msg)
				dbus_message_unref(dbus_msg);
		}
		ObjectsToDelete.pop();
	}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
}
void bluez_dbus_msg_InterfacesAdded(DBusMessage* dbus_msg, bdaddr_t & dbusBTAddress, const std::set<bdaddr_t>& BT_WhiteList, const time_t& TimeNow)
{
	std::ostringstream ssOutput;
	if (std::string(dbus_message_get_signature(dbus_msg)).compare("oa{sa{sv}}"))
		ssOutput << "Invalid Signature: " << __FILE__ << "(" << __LINE__ << ")" << std::endl;
	else
	{
		DBusMessageIter root_iter;
		dbus_message_iter_init(dbus_msg, &root_iter);
		DBusBasicValue value;
		dbus_message_iter_get_basic(&root_iter, &value);
		std::string root_object_path(value.str);

		std::string BluetoothAddress;
		const std::regex ModifiedBluetoothAddressRegex("((([[:xdigit:]]{2}_){5}))[[:xdigit:]]{2}");
		std::smatch AddressMatch;
		if (std::regex_search(root_object_path, AddressMatch, ModifiedBluetoothAddressRegex))
		{
			BluetoothAddress = AddressMatch.str();
			std::replace(BluetoothAddress.begin(), BluetoothAddress.end(), '_', ':');
			dbusBTAddress = string2ba(BluetoothAddress);
		}
		auto BT_AddressInWhitelist = BT_WhiteList.find(dbusBTAddress);
		if (BT_WhiteList.empty() || (BT_AddressInWhitelist != BT_WhiteList.end()))
		{
			dbus_message_iter_next(&root_iter);
			DBusMessageIter array1_iter;
			dbus_message_iter_recurse(&root_iter, &array1_iter);
			do
			{
				DBusMessageIter dict1_iter;
				dbus_message_iter_recurse(&array1_iter, &dict1_iter);
				DBusBasicValue value;
				dbus_message_iter_get_basic(&dict1_iter, &value);
				std::string val(value.str);
				if (ConsoleVerbosity > 3)
					ssOutput << "[                   ] [" << ba2string(dbusBTAddress) << "] " << __func__ << " " << root_object_path << " " << val << std::endl;
				if (!val.compare("org.bluez.Device1") || !val.compare("org.bluez.GattCharacteristic1"))
				{
					dbus_message_iter_next(&dict1_iter);
					DBusMessageIter array2_iter;
					dbus_message_iter_recurse(&dict1_iter, &array2_iter);
					ssOutput << bluez_dbus_msg_iter(array2_iter, dbusBTAddress, root_object_path, TimeNow); // handle the "a{sv}" portion of the message
				}
			} while (dbus_message_iter_next(&array1_iter));
		}
	}
	if (ConsoleVerbosity > 1)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
}
void bluez_dbus_msg_PropertiesChanged(DBusMessage* dbus_msg, bdaddr_t& dbusBTAddress, const std::set<bdaddr_t> & BT_WhiteList, const time_t& TimeNow)
{
	std::ostringstream ssOutput;
	if (std::string(dbus_message_get_signature(dbus_msg)).compare("sa{sv}as"))
		ssOutput << "Invalid Signature: " << __FILE__ << "(" << __LINE__ << ")" << std::endl;
	else
	{
		const std::string dbus_msg_Path(dbus_message_get_path(dbus_msg)); // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#ga18adf731bb42d324fe2624407319e4af
		std::string BluetoothAddress;
		const std::regex ModifiedBluetoothAddressRegex("((([[:xdigit:]]{2}_){5}))[[:xdigit:]]{2}");
		std::smatch AddressMatch;
		if (std::regex_search(dbus_msg_Path, AddressMatch, ModifiedBluetoothAddressRegex))
		{
			BluetoothAddress = AddressMatch.str();
			std::replace(BluetoothAddress.begin(), BluetoothAddress.end(), '_', ':');
			dbusBTAddress = string2ba(BluetoothAddress);
		}
		auto BT_AddressInWhitelist = BT_WhiteList.find(dbusBTAddress);
		if (BT_WhiteList.empty() || (BT_AddressInWhitelist != BT_WhiteList.end()))
		{
			DBusMessageIter root_iter;
			std::string root_object_path;
			dbus_message_iter_init(dbus_msg, &root_iter);
			DBusBasicValue value;
			dbus_message_iter_get_basic(&root_iter, &value);
			root_object_path = std::string(value.str);
			dbus_message_iter_next(&root_iter);
			DBusMessageIter array_iter;
			dbus_message_iter_recurse(&root_iter, &array_iter);
			if (ConsoleVerbosity > 3)
				ssOutput << "[                   ] [" << ba2string(dbusBTAddress) << "] " << __func__ << " " << dbus_msg_Path << std::endl;
			ssOutput << bluez_dbus_msg_iter(array_iter, dbusBTAddress, dbus_msg_Path, TimeNow); // handle the "a{sv}" portion of the message
		}
	}
	if (ConsoleVerbosity > 1)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
}
/////////////////////////////////////////////////////////////////////////////
int BlueZ_DBus_Mainloop(std::string& ControllerAddress, std::set<bdaddr_t>& BT_WhiteList, int& ExitValue, bool bMonitorLoggingDirectory)
{
	int rVal(0);
	time_t TimeStart(0), TimeLog(0), TimeSVG(0);
	std::ostringstream ssOutput;
	time_t TimeLastDiscovery(0); // Last time discovery was known to be running
	time(&TimeLastDiscovery);
	// Main loop
	bRun = true;
	while (bRun)
	{
		bool bDiscovering(false);
		time(&TimeStart);
		time_t TimeAdvertisment(TimeStart); // Initialize this to the current time so that we don't get a false positive on the first loop through if we don't see any advertisments for a while.
		DBusError dbus_error;
		dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
		// Connect to the system bus
		DBusConnection* dbus_conn = dbus_bus_get_private(DBUS_BUS_SYSTEM, &dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusBus.html#ga77ba5250adb84620f16007e1b023cf26
		if (dbus_error_is_set(&dbus_error)) // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#gab0ed62e9fc2685897eb2d41467c89405
		{
			if (ConsoleVerbosity > 0)
				ssOutput << "[" << getTimeISO8601(true) << "] ";
			ssOutput << "Error connecting to the D-Bus system bus: " << dbus_error.message;
			dbus_error_free(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#gaac6c14ead14829ee4e090f39de6a7568
			if (ConsoleVerbosity > 0)
				std::cout << ssOutput.str() << std::endl;
			else 
				std::cerr << ssOutput.str() << std::endl;
			ssOutput = std::ostringstream(); // reinitialize my output stringstream
		}
		else
		{
			if (ConsoleVerbosity > 0)
				ssOutput << "[" << getTimeISO8601(true) << "] ";
			ssOutput << "D-Bus connection \"" << dbus_bus_get_unique_name(dbus_conn) << "\" Opened"; // https://dbus.freedesktop.org/doc/api/html/group__DBusBus.html#ga8c10339a1e62f6a2e5752d9c2270d37b
			if (ConsoleVerbosity > 0)
				std::cout << ssOutput.str() << std::endl;
			else
				std::cerr << ssOutput.str() << std::endl;
			ssOutput = std::ostringstream(); // reinitialize my output stringstream
			std::map<bdaddr_t, std::string> BlueZAdapterMap;
			bluez_find_adapters(dbus_conn, BlueZAdapterMap);
			if (BlueZAdapterMap.empty())
			{
				bRun = false;
				rVal = 1;
				if (ConsoleVerbosity > 0)
					ssOutput << "[" << getTimeISO8601(true) << "] ";
				ssOutput << "Could not get list of adapters from BlueZ over DBus. Reverting to HCI interface.";
				if (ConsoleVerbosity > 0)
					std::cout << ssOutput.str() << std::endl;
				else
					std::cerr << ssOutput.str() << std::endl;
				ssOutput = std::ostringstream(); // reinitialize my output stringstream
			}
			else
			{
				std::string BlueZAdapter(BlueZAdapterMap.cbegin()->second);
				if (!ControllerAddress.empty())
					if (auto const& search = BlueZAdapterMap.find(string2ba(ControllerAddress)); search != BlueZAdapterMap.end())
						BlueZAdapter = search->second;

				if (bluez_power_on(dbus_conn, BlueZAdapter.c_str()))
				{
					bluez_filter_le(dbus_conn, BlueZAdapter.c_str());
					bluez_dbus_FindExistingDevices(dbus_conn, BT_WhiteList); // This pulls data from BlueZ on devices that BlueZ is already keeping track of
					if (bluez_discovery(dbus_conn, BlueZAdapter.c_str(), true))
					{
						bDiscovering = true;
						dbus_connection_flush(dbus_conn); // https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#ga10e68d9d2f41d655a4151ddeb807ff54
						std::vector<std::string> MatchRules;
						MatchRules.push_back("type='signal',sender='org.bluez',member='InterfacesAdded'");
						MatchRules.push_back("type='signal',sender='org.bluez',member='PropertiesChanged'");
						for (auto& MatchRule : MatchRules)
						{
							if (ConsoleVerbosity > 0)
								ssOutput << "[                   ] ";
							ssOutput << "Add Match Rule: \"" << MatchRule << "\"";
							bool MatchRuleError(false);
							dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
							dbus_bus_add_match(dbus_conn, MatchRule.c_str(), &dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusBus.html#ga4eb6401ba014da3dbe3dc4e2a8e5b3ef
							if (dbus_error_is_set(&dbus_error))
							{
								ssOutput << " Error: " << dbus_error.message;
								dbus_error_free(&dbus_error);
								MatchRuleError = true;
							}
							if (ConsoleVerbosity > 1)
								std::cout << ssOutput.str() << std::endl;
							else if (MatchRuleError)
								std::cerr << ssOutput.str() << std::endl;
							ssOutput = std::ostringstream(); // reinitialize my output stringstream
						}
						time_t TimeNow(0);
						do
						{
							// Wait for access to the D-Bus
							if (!dbus_connection_read_write(dbus_conn, 1000)) // https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#ga371163b4955a6e0bf0f1f70f38390c14
							{
								time(&TimeNow);
								if (ConsoleVerbosity > 0)
									ssOutput << "[" << timeToISO8601(TimeNow, true) << "] ";
								ssOutput << "D-Bus connection Closed";
								if (ConsoleVerbosity > 0)
									std::cout << ssOutput.str() << std::endl;
								else
									std::cerr << ssOutput.str() << std::endl;
								ssOutput = std::ostringstream(); // reinitialize my output stringstream
								bRun = false;
							}
							else
							{
								time(&TimeNow);
								// Pop first message on D-Bus connection
								DBusMessage* dbus_msg = dbus_connection_pop_message(dbus_conn); // https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#ga1e40d994ea162ce767e78de1c4988566

								// If there is nothing to receive we get a NULL
								if (dbus_msg != nullptr)
								{
									if (DBUS_MESSAGE_TYPE_SIGNAL == dbus_message_get_type(dbus_msg))
									{
										const std::string dbus_msg_Member(dbus_message_get_member(dbus_msg)); // https://dbus.freedesktop.org/doc/api/html/group__DBusMessage.html#gaf5c6b705c53db07a5ae2c6b76f230cf9
										bdaddr_t localBTAddress({ 0 });
										if (!dbus_msg_Member.compare("InterfacesAdded"))
											bluez_dbus_msg_InterfacesAdded(dbus_msg, localBTAddress, BT_WhiteList, TimeNow);
										else if (!dbus_msg_Member.compare("PropertiesChanged"))
											bluez_dbus_msg_PropertiesChanged(dbus_msg, localBTAddress, BT_WhiteList, TimeNow);
										auto DeviceTypeMap = AllThermometers.find(localBTAddress);
										if (DeviceTypeMap != AllThermometers.end())
										{
											if ((DeviceTypeMap->second != ThermometerType::Unknown) && (DeviceTypeMap->second != ThermometerType::RUUVI))
											{
												// If we have a Govee thermometer, we need to check if we are in the middle of a connection process and if so, continue it.
												// This is needed because the connection process is asynchronous and can take several seconds to complete.
												// The connection process is as follows:
												// 1. Connect to the device
												// 2. Enable notifications
												// 3. Send TX1
												// 4. Send TX2
												// 5. Start downloading data
												// 6. Disconnect from the device
												auto GoveeDevice = GoveeDevices.find(localBTAddress);
												if (GoveeDevice != GoveeDevices.end())
												{
													switch (GoveeDevice->second.GetState())
													{
													case Govee_Device::ConnectionState::StartConnect:
														GoveeDevice->second.NextState();
														bluez_device_connect(dbus_conn, BlueZAdapter.c_str(), localBTAddress);
														break;
													case Govee_Device::ConnectionState::StartNotify:
														GoveeDevice->second.NextState();
														bluez_enable_notifications(dbus_conn, BlueZAdapter.c_str(), localBTAddress);
														break;
													case Govee_Device::ConnectionState::SendTX1:
														GoveeDevice->second.NextState();
														bluez_Write_TX(dbus_conn, BlueZAdapter.c_str(), localBTAddress); // this is needed to trigger the authentication process on the Govee device
														break;
													case Govee_Device::ConnectionState::SendTX2:
														GoveeDevice->second.NextState();
														bluez_Write_TX(dbus_conn, BlueZAdapter.c_str(), localBTAddress, false);
														//if (ConsoleVerbosity > 0)
														//	ssOutput << "[" << getTimeISO8601(true) << "] ";
														//if (ConsoleVerbosity > 3)
														//	ssOutput << std::boolalpha << "bluez_send_TX1 = " << (GoveeDevice->second.GetState() == Govee_Device::ConnectionState::SendTX1) << " bluez_download: " << (GoveeDevice->second.GetState() == Govee_Device::ConnectionState::StartDownloading);
														//if (ConsoleVerbosity > 0)
														//	ssOutput << std::endl;
														break;
													case Govee_Device::ConnectionState::StartDownloading:
														GoveeDevice->second.NextState();
														bluez_device_download(dbus_conn, BlueZAdapter.c_str(), localBTAddress);
														break;
													case Govee_Device::ConnectionState::Disconnect:
														GoveeDevice->second.NextState();
														bluez_device_disconnect(dbus_conn, BlueZAdapter.c_str(), localBTAddress);
														break;
													}
												}
											}
											else if (DeviceTypeMap->second == ThermometerType::RUUVI)
											{
												auto RuuviDevice = RuuviDevices.find(localBTAddress);
												if (RuuviDevice != RuuviDevices.end())
												{
													switch (RuuviDevice->second.GetState())
													{
													case Ruuvi_Device::ConnectionState::StartConnect:
														RuuviDevice->second.NextState();
														bluez_device_connect(dbus_conn, BlueZAdapter.c_str(), localBTAddress);
														break;
													case Ruuvi_Device::ConnectionState::StartNotify:
														RuuviDevice->second.NextState();
														bluez_enable_notifications(dbus_conn, BlueZAdapter.c_str(), localBTAddress);
														break;
													case Ruuvi_Device::ConnectionState::StartDownloading:
														RuuviDevice->second.NextState();
														bluez_device_download(dbus_conn, BlueZAdapter.c_str(), localBTAddress);
														break;
													case Ruuvi_Device::ConnectionState::Disconnect:
														RuuviDevice->second.NextState();
														bluez_device_disconnect(dbus_conn, BlueZAdapter.c_str(), localBTAddress);
														break;
													}
												}
											}
											for (const auto& a : GoveeDevices)
												if (a.second.GetLastReading().IsValid() && a.second.GetLastReading().Time > TimeAdvertisment)
													TimeAdvertisment = a.second.GetLastReading().Time;
											for (const auto& a : RuuviDevices)
												if (a.second.GetLastReading().IsValid() && a.second.GetLastReading().Time > TimeAdvertisment)
													TimeAdvertisment = a.second.GetLastReading().Time;
										}
									}
									dbus_message_unref(dbus_msg); // Free the message
								}
							}
							if ((!SVGDirectory.empty()) && (difftime(TimeNow, TimeSVG) > DAY_SAMPLE))
							{
								if (ConsoleVerbosity > 1)
									std::cout << "[" << timeToISO8601(TimeNow, true) << "] " << std::dec << DAY_SAMPLE << " seconds or more have passed. Writing SVG Files" << std::endl;
								TimeSVG = (TimeNow / DAY_SAMPLE) * DAY_SAMPLE; // hack to try to line up TimeSVG to be on a five minute period
								WriteAllSVG(GoveeMRTGLogs);
								WriteAllSVG(RuuviMRTGLogs);
							}
#ifdef OLD_CONNECT_AND_DOWNLOAD
							if ((DaysBetweenDataDownload > 0) && !LogDirectory.empty())
							{
								for (auto const& [TheAddress, LogData] : GoveeTemperatures)
								{
									if (!LogData.empty())
									{
										int BatteryToRecord = LogData.front().GetBattery();
										time_t LastDownloadTime = 0;
										auto RecentDownload = GoveeLastDownload.find(TheAddress);
										if (RecentDownload != GoveeLastDownload.end())
											LastDownloadTime = RecentDownload->second;
										// Don't try to download more often than once a week, because it uses more battery than just the advertisments
										if (difftime(TimeNow, LastDownloadTime) > (60 * 60 * 24 * DaysBetweenDataDownload))
										{
											time_t DownloadTime = ConnectAndDownload(dbus_conn, BlueZAdapter.c_str(), TheAddress, LastDownloadTime, BatteryToRecord);
											if (DownloadTime > 0)
											{
												if (RecentDownload != GoveeLastDownload.end())
													RecentDownload->second = DownloadTime;
												else
													GoveeLastDownload.insert_or_assign(TheAddress, DownloadTime);
											}
										}
									}
								}
							}
#endif // OLD_CONNECT_AND_DOWNLOAD
							if (difftime(TimeNow, TimeLog) > LogFileTime)
							{
								if (ConsoleVerbosity > 1)
									std::cout << "[" << getTimeISO8601(true) << "] " << std::dec << LogFileTime << " seconds or more have passed. Writing LOG Files" << std::endl;
								TimeLog = TimeNow;
								GenerateLogFile(GoveeTemperatures);
								GeneratePersistenceFile(AllThermometers, GoveeDevices, RuuviDevices);
								GenerateCacheFile(GoveeMRTGLogs); // flush FakeMRTG data to cache files
								GenerateLogFile(RuuviTemperatures);
								GenerateCacheFile(RuuviMRTGLogs); // flush FakeMRTG data to cache files
								if (bMonitorLoggingDirectory)
									MonitorLoggedData();
								if (ConsoleVerbosity > 2)
									for (auto& [btAddress, device] : GoveeDevices)
										for (auto& [UUID, Path] : device.bluez_Characteristics)
											std::cout << "[-------------------] [" << ba2string(btAddress) << "] " << UUID << " " << Path << std::endl;
							}
							if ((MaxMinutesBetweenBluetoothAdvertisments > 0) && (TimeAdvertisment > 0))
							{
								if (difftime(TimeNow, TimeAdvertisment) > MaxMinutesBetweenBluetoothAdvertisments * 60) // Hack to force scanning restart regularly
								{
									if (ConsoleVerbosity > 0)
										std::cout << "[" << getTimeISO8601(true) << "] ";
									std::cout << "No recent Bluetooth LE Advertisments! (> " << MaxMinutesBetweenBluetoothAdvertisments << " Minutes)" << std::endl;
									//btRVal = bt_LEScan(BlueToothDevice_Handle, true, BT_WhiteList, HCI_Passive_Scanning);
									//if (btRVal < 0)
									//{
									bRun = false;	// rely on inetd to restart entire process
									ExitValue = EXIT_FAILURE;
									//}
								}
							}
#ifdef DEBUG
						} while (bRun && difftime(TimeNow, TimeStart) < 300); // Maintain DBus connection for no more than 5 minutes
#else
						} while (bRun && difftime(TimeNow, TimeStart) < (60 * 60 * 24));  // Maintain DBus connection for no more than 24 hours
#endif // DEBUG
						for (auto& MatchRule : MatchRules)
						{
							if (ConsoleVerbosity > 0)
								ssOutput << "[                   ] ";
							ssOutput << "Remove Match Rule: \"" << MatchRule << "\"";
							bool MatchRuleError(false);
							dbus_error_init(&dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusErrors.html#ga8937f0b7cdf8554fa6305158ce453fbe
							dbus_bus_remove_match(dbus_conn, MatchRule.c_str(), &dbus_error); // https://dbus.freedesktop.org/doc/api/html/group__DBusBus.html#ga4eb6401ba014da3dbe3dc4e2a8e5b3ef
							if (dbus_error_is_set(&dbus_error))
							{
								ssOutput << " Error: " << dbus_error.message;
								dbus_error_free(&dbus_error);
								MatchRuleError = true;
							}
							if (ConsoleVerbosity > 1)
								std::cout << ssOutput.str() << std::endl;
							else if (MatchRuleError)
								std::cerr << ssOutput.str() << std::endl;
							ssOutput = std::ostringstream(); // reinitialize my output stringstream
						}
						time(&TimeLastDiscovery);
						bluez_discovery(dbus_conn, BlueZAdapter.c_str(), false);
						bluez_dbus_RemoveKnownDevices(dbus_conn, BlueZAdapter.c_str(), AllThermometers);
						//bluez_filter_le(dbus_conn, BlueZAdapter.c_str(), false, false); // remove discovery filter
					}
					else
						bluez_power_on(dbus_conn, BlueZAdapter.c_str(), false);
				}
			}
			if (ConsoleVerbosity > 0)
				ssOutput << "[" << getTimeISO8601(true) << "] ";
			ssOutput << "D-Bus connection \"" << dbus_bus_get_unique_name(dbus_conn) << "\" Closed"; // https://dbus.freedesktop.org/doc/api/html/group__DBusBus.html#ga8c10339a1e62f6a2e5752d9c2270d37b
			if (ConsoleVerbosity > 0)
				std::cout << ssOutput.str() << std::endl;
			else
				std::cerr << ssOutput.str() << std::endl;
			ssOutput = std::ostringstream(); // reinitialize my output stringstream
			dbus_connection_close(dbus_conn);	// https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#ga2522ac5075dfe0a1535471f6e045e1ee
			dbus_connection_unref(dbus_conn);	// https://dbus.freedesktop.org/doc/api/html/group__DBusConnection.html#ga6385ff09bc108238c4429e7c195dab25
		}
		if (bRun && !bDiscovering)
		{
			// Discovery could not be started. Don't retry in a tight loop, and let --restart apply here as well.
			if ((MaxMinutesBetweenBluetoothAdvertisments > 0) && (difftime(time(nullptr), TimeLastDiscovery) > MaxMinutesBetweenBluetoothAdvertisments * 60))
			{
				if (ConsoleVerbosity > 0)
					std::cout << "[" << getTimeISO8601(true) << "] ";
				std::cout << "Bluetooth discovery could not be started! (> " << MaxMinutesBetweenBluetoothAdvertisments << " Minutes)" << std::endl;
				bRun = false;	// rely on systemd to restart entire process
				ExitValue = EXIT_FAILURE;
			}
			else
				sleep(5); // a signal ends this early
		}
	}
	GenerateLogFile(GoveeTemperatures); // flush contents of accumulated map to logfiles
	GeneratePersistenceFile(AllThermometers, GoveeDevices, RuuviDevices);
	GenerateLogFile(RuuviTemperatures); // flush contents of accumulated map to logfiles
	return(rVal);
}
/////////////////////////////////////////////////////////////////////////////
// https://www.kernel.org/doc/html/latest/driver-api/rfkill.html
// Helper function to get rfkill type name
const char* rfkillTypeName(const uint8_t type) 
{
	switch (type)
	{
	case RFKILL_TYPE_ALL: return "All";
	case RFKILL_TYPE_WLAN: return "Wireless LAN";
	case RFKILL_TYPE_BLUETOOTH: return "Bluetooth";
	case RFKILL_TYPE_UWB: return "Ultra-Wideband";
	case RFKILL_TYPE_WIMAX: return "WiMAX";
	case RFKILL_TYPE_WWAN: return "Wireless WAN";
	case RFKILL_TYPE_GPS: return "GPS";
	case RFKILL_TYPE_FM: return "FM Radio";
	default: return "Unknown";
	}
}

// Function to check Bluetooth status
bool rfkillisBluetoothSoftBlocked()
{
	bool result = false;
	std::ostringstream ssOutput;
	const char* rfkillPath = "/dev/rfkill";

	// Open rfkill device in read-only, non-blocking mode
	int fd = open(rfkillPath, O_RDONLY | O_NONBLOCK);
	if (fd < 0)
	{
		if (ConsoleVerbosity > 0)
			ssOutput << "[" << getTimeISO8601(true) << "] ";
		ssOutput << rfkillPath << " Error opening for reading: " << strerror(errno) << std::endl;
	}
	else
	{
		struct rfkill_event event;
		ssize_t len;

		// Read all available events (non-blocking)
		while (true)
		{
			len = read(fd, &event, sizeof(event));
			if (len < 0)
			{
				if (errno == EAGAIN || errno == EWOULDBLOCK)
				{
					// No more data available
					break;
				}
				else
				{
					if (ConsoleVerbosity > 0)
						ssOutput << "[" << getTimeISO8601(true) << "] ";
					ssOutput << rfkillPath << " Read error: " << strerror(errno) << std::endl;
					break;
				}
			}

			if (len != sizeof(event))
			{
				if (ConsoleVerbosity > 0)
					ssOutput << "[" << getTimeISO8601(true) << "] ";
				ssOutput << rfkillPath << " Short read from rfkill device." << std::endl;
				break;
			}

			if (event.soft || event.hard || (ConsoleVerbosity > 1))
			{
				if (event.soft || event.hard)
					result = true; // If any device is blocked, set result to true
				// Print event info
				if (ConsoleVerbosity > 0)
					ssOutput << "[" << getTimeISO8601(true) << "] ";
				ssOutput << rfkillPath << " " << static_cast<int>(event.idx)
					<< " " << rfkillTypeName(event.type)
					<< ", Blocked: " << ((event.soft || event.hard) ? "YES" : "NO")
					<< " (Soft: " << (event.soft ? "yes" : "no")
					<< ", Hard: " << (event.hard ? "yes" : "no") << ")"
					<< std::endl;
			}
		}
		close(fd);
	}
	if (ConsoleVerbosity > 0)
		std::cout << ssOutput.str();
	else
		std::cerr << ssOutput.str();
	return(result);
}

// Function to soft unblock Bluetooth
bool rfkillUnblockBluetooth()
{
	bool result = false;
	std::ostringstream ssOutput;
	const char* rfkillPath = "/dev/rfkill";

	// Open /dev/rfkill for writing in binary mode
	std::ofstream rfkillFile(rfkillPath, std::ios::out | std::ios::binary);
	if (!rfkillFile.is_open())
	{
		ssOutput << rfkillPath << " Error opening for writing." << std::endl;
	}
	else
	{
		struct rfkill_event event;
		std::memset(&event, 0, sizeof(event));
		event.op = RFKILL_OP_CHANGE_ALL;     // Change state
		event.type = RFKILL_TYPE_BLUETOOTH;  // Target Bluetooth
		event.soft = 0;                      // 0 = unblock, 1 = block

		// Write the event to /dev/rfkill
		rfkillFile.write(reinterpret_cast<const char*>(&event), sizeof(event));
		if (!rfkillFile)
		{
			ssOutput << rfkillPath << " Error writing" << std::endl;
		}
		else
		{
			result = true;
			ssOutput << rfkillPath << " Bluetooth soft unblock request sent successfully." << std::endl;
		}
	}
	if (ConsoleVerbosity > 0)
		std::cout << "[" << getTimeISO8601(true) << "] " << ssOutput.str();
	else
		std::cerr << ssOutput.str();
	return(result);
}
/////////////////////////////////////////////////////////////////////////////
static void usage(int argc, char **argv)
{
	std::cout << "Usage: " << argv[0] << " [options]" << std::endl;
	std::cout << "  " << ProgramVersionString << std::endl;
	std::cout << "  Options:" << std::endl;
	std::cout << "    -h | --help          Print this message" << std::endl;
	std::cout << "    -l | --log name      Logging Directory [" << LogDirectory << "]" << std::endl;
	std::cout << "    -t | --time seconds  Time between log file writes [" << LogFileTime << "]" << std::endl;
	std::cout << "    -v | --verbose level stdout verbosity level [" << ConsoleVerbosity << "]" << std::endl;
	std::cout << "    -m | --mrtg XX:XX:XX:XX:XX:XX Get last value for this address" << std::endl;
	std::cout << "    -o | --only XX:XX:XX:XX:XX:XX only report this address" << std::endl;
	std::cout << "    -C | --controller XX:XX:XX:XX:XX:XX use the controller with this address" << std::endl;
	std::cout << "    -a | --average minutes [" << MinutesAverage << "]" << std::endl;
	std::cout << "    -f | --cache name    cache file directory [" << CacheDirectory << "]" << std::endl;
	std::cout << "    -s | --svg name      SVG output directory [" << SVGDirectory << "]" << std::endl;
	std::cout << "    -i | --index name    HTML index file for SVG files" << std::endl;
	std::cout << "    -T | --titlemap name SVG title fully qualified filename [" << SVGTitleMapFilename << "]" << std::endl;
	std::cout << "    -c | --celsius       SVG output using degrees C [" << std::boolalpha << !SVGFahrenheit << "]" << std::endl;
	std::cout << "    -b | --battery graph Draw the battery status on SVG graphs. 1:daily, 2:weekly, 4:monthly, 8:yearly" << std::endl;
	std::cout << "    -x | --minmax graph  Draw the minimum and maximum temperature and humidity status on SVG graphs. 1:daily, 2:weekly, 4:monthly, 8:yearly" << std::endl;
	std::cout << "    -d | --download days Periodically attempt to connect and download stored data" << std::endl;
	std::cout << "    -n | --no-bluetooth  Monitor Logging Directory and process logs without Bluetooth Scanning" << std::endl;
	std::cout << "    -M | --monitor       Monitor Logging Directory" << std::endl;
	std::cout << "    -r | --restart       Maximum minutes between Bluetooth advertisments [" << MaxMinutesBetweenBluetoothAdvertisments << "]" << std::endl;
#ifdef _BLUEZ_HCI_
	std::cout << "    -H | --HCI           Prefer deprecated BlueZ HCI interface instead of DBus" << std::endl;
	std::cout << "    -p | --passive       Bluetooth LE Passive Scanning" << std::endl;
	#endif // _BLUEZ_HCI_
	std::cout << std::endl;
}
static const char short_options[] = "hl:t:v:m:o:C:a:f:s:i:T:cb:x:d::pnHMR:";
static const struct option long_options[] = {
		{ "help",   no_argument,       NULL, 'h' },
		{ "log",    required_argument, NULL, 'l' },
		{ "time",   required_argument, NULL, 't' },
		{ "verbose",required_argument, NULL, 'v' },
		{ "mrtg",	required_argument, NULL, 'm' },
		{ "only",	required_argument, NULL, 'o' },
		{ "controller", required_argument, NULL, 'C' },
		{ "average",required_argument, NULL, 'a' },
		{ "cache",	required_argument, NULL, 'f' },
		{ "svg",	required_argument, NULL, 's' },
		{ "index",	required_argument, NULL, 'i' },
		{ "titlemap",required_argument,NULL, 'T' },
		{ "celsius",no_argument,       NULL, 'c' },
		{ "battery",required_argument, NULL, 'b' },
		{ "minmax",	required_argument, NULL, 'x' },
		{ "download",optional_argument,NULL, 'd' },
		{ "passive",no_argument,       NULL, 'p' },
		{ "no-bluetooth",no_argument,  NULL, 'n' },
		{ "HCI",	no_argument,       NULL, 'H' },
		{ "monitor",no_argument,       NULL, 'M' },
		{ "restart",required_argument, NULL, 'R' },
		{ 0, 0, 0, 0 }
};
/////////////////////////////////////////////////////////////////////////////
int main(int argc, char **argv)
{
	///////////////////////////////////////////////////////////////////////////////////////////////
	bool bUse_HCI_Interface(false);
	bool bUse_HCI_Passive(false);
	bool bMonitorLoggingDirectory(false);
	std::string ControllerAddress;
	std::string MRTGAddress;
	std::set<bdaddr_t> BT_WhiteList;
	bdaddr_t OnlyFilterAddress = { 0 };

	int option(0);
	while ((option = getopt_long(argc, argv, short_options, long_options, NULL)) != -1)
	{
		std::string TempString;
		std::filesystem::path TempPath;
		switch (option)
		{
		case 0: /* getopt_long() flag */
			break;
		case '?':
		case 'h':	// --help
			usage(argc, argv);
			exit(EXIT_SUCCESS);
		case 'l':	// --log
			TempPath = std::string(optarg);
			while (TempPath.filename().empty() && (TempPath != TempPath.root_directory())) // This gets rid of the "/" on the end of the path
				TempPath = TempPath.parent_path();
			if (ValidateDirectory(TempPath))
				LogDirectory = TempPath;
			break;
		case 't':	// --time
			try { LogFileTime = std::stoi(optarg); }
			catch (const std::invalid_argument& ia) { std::cerr << "Invalid argument: " << ia.what() << std::endl; exit(EXIT_FAILURE); }
			catch (const std::out_of_range& oor) { std::cerr << "Out of Range error: " << oor.what() << std::endl; exit(EXIT_FAILURE); }
			break;
		case 'v':	// --verbose
			try { ConsoleVerbosity = std::stoi(optarg); }
			catch (const std::invalid_argument& ia) { std::cerr << "Invalid argument: " << ia.what() << std::endl; exit(EXIT_FAILURE); }
			catch (const std::out_of_range& oor) { std::cerr << "Out of Range error: " << oor.what() << std::endl; exit(EXIT_FAILURE); }
			if ((ConsoleVerbosity > 0) && isatty(STDERR_FILENO) && getenv("TERM") != NULL && getenv("TERM")[0] != 'd')
			{
				ConsoleRed = ("\033[31m");
				ConsoleGreen = ("\033[32m");
				ConsoleYellow = ("\033[33m");
				ConsoleBlue = ("\033[34m");
				ConsoleMagenta = ("\033[35m");
				ConsoleCyan = ("\033[36m");
				ConsoleWhite = ("\033[37m");
				ConsoleReset = ("\033[0m");
			}
			break;
		case 'm':	// --mrtg
			MRTGAddress = std::string(optarg);
			break;
		case 'o':	// --only
			OnlyFilterAddress = string2ba(optarg);
			if (OnlyFilterAddress.b[0] != 0)
				BT_WhiteList.insert(OnlyFilterAddress);
			break;
		case 'C':	// --controller
			ControllerAddress = std::string(optarg);
			break;
		case 'a':	// --average
			try { MinutesAverage = std::stoi(optarg); }
			catch (const std::invalid_argument& ia) { std::cerr << "Invalid argument: " << ia.what() << std::endl; exit(EXIT_FAILURE); }
			catch (const std::out_of_range& oor) { std::cerr << "Out of Range error: " << oor.what() << std::endl; exit(EXIT_FAILURE); }
			break;
		case 'f':	// --cache
			TempPath = std::string(optarg);
			while (TempPath.filename().empty() && (TempPath != TempPath.root_directory())) // This gets rid of the "/" on the end of the path
				TempPath = TempPath.parent_path();
			if (ValidateDirectory(TempPath))
				CacheDirectory = TempPath;
			break;
		case 'd':	// --download
			if (optarg == NULL && optind < argc && argv[optind][0] != '-') // HACK: See https://cfengine.com/blog/2021/optional-arguments-with-getopt-long/
				optarg = argv[optind++];
			if (optarg != NULL)
			{
				try { DaysBetweenDataDownload = std::stoi(optarg); }
				catch (const std::invalid_argument& ia) { std::cerr << "Invalid argument: " << ia.what() << std::endl; exit(EXIT_FAILURE); }
				catch (const std::out_of_range& oor) { std::cerr << "Out of Range error: " << oor.what() << std::endl; exit(EXIT_FAILURE); }
			}
			else
				DaysBetweenDataDownload = 14;
			break;
		case 'n':	// --no-bluetooth
			UseBluetooth = false;
			break;
		case 'p':	// --passive
			bUse_HCI_Passive = true;
			break;
		case 's':	// --svg
			TempPath = std::string(optarg);
			while (TempPath.filename().empty() && (TempPath != TempPath.root_directory())) // This gets rid of the "/" on the end of the path
				TempPath = TempPath.parent_path();
			if (ValidateDirectory(TempPath))
				SVGDirectory = TempPath;
			break;
		case 'i':	// --index
			TempPath = std::string(optarg);
			SVGIndexFilename = TempPath;
			break;
		case 'T':	// --titlemap
			TempPath = std::string(optarg);
			if (ReadTitleMap(TempPath))
				SVGTitleMapFilename = TempPath;
			break;
		case 'c':	// --celsius
			SVGFahrenheit = false;
			break;
		case 'b':	// --battery
			try { SVGBattery = std::stoi(optarg); }
			catch (const std::invalid_argument& ia) { std::cerr << "Invalid argument: " << ia.what() << std::endl; exit(EXIT_FAILURE); }
			catch (const std::out_of_range& oor) { std::cerr << "Out of Range error: " << oor.what() << std::endl; exit(EXIT_FAILURE); }
			break;
		case 'x':	// --minmax
			try { SVGMinMax = std::stoi(optarg); }
			catch (const std::invalid_argument& ia) { std::cerr << "Invalid argument: " << ia.what() << std::endl; exit(EXIT_FAILURE); }
			catch (const std::out_of_range& oor) { std::cerr << "Out of Range error: " << oor.what() << std::endl; exit(EXIT_FAILURE); }
			break;
		case 'H':
			bUse_HCI_Interface = true;
			break;
		case 'M':
			bMonitorLoggingDirectory = true;
			break;
		case 'R':
			try { MaxMinutesBetweenBluetoothAdvertisments = std::stoi(optarg); }
			catch (const std::invalid_argument& ia) { std::cerr << "Invalid argument: " << ia.what() << std::endl; exit(EXIT_FAILURE); }
			catch (const std::out_of_range& oor) { std::cerr << "Out of Range error: " << oor.what() << std::endl; exit(EXIT_FAILURE); }
			break;
		default:
			usage(argc, argv);
			exit(EXIT_FAILURE);
		}
	}
	///////////////////////////////////////////////////////////////////////////////////////////////
	if (!MRTGAddress.empty())
	{
		GetMRTGOutput(MRTGAddress, MinutesAverage);
		exit(EXIT_SUCCESS);
	}
	///////////////////////////////////////////////////////////////////////////////////////////////
	if (!SVGIndexFilename.empty())
	{
		WriteSVGIndex(LogDirectory, SVGIndexFilename);
		exit(EXIT_SUCCESS);
	}
	int ExitValue = EXIT_SUCCESS;
	///////////////////////////////////////////////////////////////////////////////////////////////
	if (ConsoleVerbosity > 0)
	{
		std::cout << "[" << getTimeISO8601(true) << "] " << ProgramVersionString << std::endl;
		if (ConsoleVerbosity > 1)
		{
			std::cout << "[                   ]  verbose: " << ConsoleVerbosity << std::endl;
			std::cout << "[                   ]      log: " << LogDirectory << std::endl;
			std::cout << "[                   ]    cache: " << CacheDirectory << std::endl;
			std::cout << "[                   ]      svg: " << SVGDirectory << std::endl;
			std::cout << "[                   ]  battery: " << SVGBattery << std::endl;
			std::cout << "[                   ]   minmax: " << SVGMinMax << std::endl;
			std::cout << "[                   ]  celsius: " << std::boolalpha << !SVGFahrenheit << std::endl;
			std::cout << "[                   ] titlemap: " << SVGTitleMapFilename << std::endl;
			std::cout << "[                   ]     time: " << LogFileTime << std::endl;
			std::cout << "[                   ]  average: " << MinutesAverage << std::endl;
			std::cout << "[                   ] download: " << DaysBetweenDataDownload << " (days between data download)" << std::endl;
			std::cout << "[                   ]  passive: " << std::boolalpha << bUse_HCI_Passive << std::endl;
			std::cout << "[                   ] no-bluetooth: " << std::boolalpha << !UseBluetooth << std::endl;
			std::cout << "[                   ]      HCI: " << std::boolalpha << bUse_HCI_Interface << std::endl;
		}
		if (!BT_WhiteList.empty())
		{
			std::cout << "[                   ] only listening to:";
			for (auto const& TheAddress : BT_WhiteList)
				std::cout << " [" << ba2string(TheAddress) << "]";
			std::cout << std::endl;
		}
	}
	else
		std::cerr << ProgramVersionString << " (starting)" << std::endl;
	///////////////////////////////////////////////////////////////////////////////////////////////
	tzset();
	///////////////////////////////////////////////////////////////////////////////////////////////
	if (!SVGDirectory.empty())
	{
		if (SVGTitleMapFilename.empty()) // If this wasn't set as a parameter, look in the SVG Directory for a default titlemap
			SVGTitleMapFilename = std::filesystem::path(SVGDirectory / "gvh-titlemap.txt");
		ReadTitleMap(SVGTitleMapFilename);
	}
	ReadPersistenceFile(AllThermometers, GoveeDevices, RuuviDevices);
	if (UseBluetooth)
	{
		if (!SVGDirectory.empty())
		{
			ReadCacheDirectory(); // if cache directory is configured, read it before reading all the normal logs
			ReadLoggedData(); // only read the logged data if creating SVG files
			GenerateCacheFile(GoveeMRTGLogs); // update cache files if any new data was in logs
			GenerateCacheFile(RuuviMRTGLogs); // flush FakeMRTG data to cache files
			WriteAllSVG(GoveeMRTGLogs);
			WriteAllSVG(RuuviMRTGLogs);
		}
		if (rfkillisBluetoothSoftBlocked()) // Check rfkill status before trying to use Bluetooth. This will print a message and exit if Bluetooth is blocked by rfkill
			rfkillUnblockBluetooth(); // Try to unblock Bluetooth if it is blocked by rfkill. This will print a message and exit if it fails to unblock Bluetooth
		rfkillisBluetoothSoftBlocked(); // Check rfkill status again after trying to unblock, to show the new status
		///////////////////////////////////////////////////////////////////////////////////////////////
		// Set up CTR-C signal handler
		typedef void(*SignalHandlerPointer)(int);
		SignalHandlerPointer previousHandlerSIGINT = std::signal(SIGINT, SignalHandlerSIGINT);	// Install CTR-C signal handler
		SignalHandlerPointer previousHandlerSIGHUP = std::signal(SIGHUP, SignalHandlerSIGHUP);	// Install Hangup signal handler
		///////////////////////////////////////////////////////////////////////////////////////////////
		// I'm setting up the crypto environment at a wide scope only because I maight want to use the legacy code for the rc5 stuff when I clean up the functions.
		// I didn't need to use the OSSL_PROVIDER_load(NULL, "default"); and OSSL_PROVIDER_load(NULL, "legacy"); calls at all if I only want to use the AES code from openssl
		// copying some crypto code from elsewhere https://stackoverflow.com/questions/6908785/openssl-libcrypto-aes-128-encoding-using-the-key
		OSSL_PROVIDER* defaultp = OSSL_PROVIDER_load(NULL, "default");
		OSSL_PROVIDER* legacy = OSSL_PROVIDER_load(NULL, "legacy");
		///////////////////////////////////////////////////////////////////////////////////////////////
		if (!bUse_HCI_Interface)	// BlueZ over DBus is the recommended method of Bluetooth
			bUse_HCI_Interface = (0 != BlueZ_DBus_Mainloop(ControllerAddress, BT_WhiteList, ExitValue, bMonitorLoggingDirectory));
		#ifdef _BLUEZ_HCI_
		if (bUse_HCI_Interface)	// The HCI interface for bluetooth is deprecated, with BlueZ over DBus being preferred
			BlueZ_HCI_MainLoop(ControllerAddress, BT_WhiteList, ExitValue, bMonitorLoggingDirectory, bUse_HCI_Passive);
		#endif // _BLUEZ_HCI_
		GeneratePersistenceFile(AllThermometers, GoveeDevices, RuuviDevices);
		///////////////////////////////////////////////////////////////////////////////////////////////
		OSSL_PROVIDER_unload(legacy);
		OSSL_PROVIDER_unload(defaultp);
		///////////////////////////////////////////////////////////////////////////////////////////////
		std::signal(SIGHUP, previousHandlerSIGHUP);	// Restore original Hangup signal handler
		std::signal(SIGINT, previousHandlerSIGINT);	// Restore original Ctrl-C signal handler
		///////////////////////////////////////////////////////////////////////////////////////////////
	}
	else if ((!UseBluetooth) && (!LogDirectory.empty()) && (!SVGDirectory.empty()))
	{
		if (ConsoleVerbosity > 0)
			std::cout << "[" << getTimeISO8601(true) << "] " << ProgramVersionString << " Running in --no-bluetooth mode" << std::endl;
		else
			std::cerr << ProgramVersionString << " Running in --no-bluetooth mode" << std::endl;

		if (SVGTitleMapFilename.empty()) // If this wasn't set as a parameter, look in the SVG Directory for a default titlemap
		{
			std::ostringstream TitleMapFilename;
			TitleMapFilename << SVGDirectory;
			TitleMapFilename << "/gvh-titlemap.txt";
			SVGTitleMapFilename = TitleMapFilename.str();
		}
		ReadTitleMap(SVGTitleMapFilename);
		ReadCacheDirectory(); // if cache directory is configured, read it before reading all the normal logs
		ReadLoggedData();

		auto previousHandlerSIGINT = std::signal(SIGINT, SignalHandlerSIGINT);	// Install CTR-C signal handler
		auto previousHandlerSIGHUP = std::signal(SIGHUP, SignalHandlerSIGHUP);	// Install Hangup signal handler
		auto previousAlarmHandler = std::signal(SIGALRM, SignalHandlerSIGALRM);	// Install Alarm signal handler
		bRun = true;
		while (bRun)
		{
			sigset_t set;
			sigemptyset(&set);
			sigaddset(&set, SIGALRM);
			sigaddset(&set, SIGINT);
			sigaddset(&set, SIGHUP);
			alarm(5 * 60);
			if (ConsoleVerbosity > 0)
				std::cout << "[" << getTimeISO8601(true) << "] Alarm Set" << std::endl;
			int sig = 0;
			sigwait(&set, &sig);
			if (sig == SIGALRM)
			{
				if (ConsoleVerbosity > 0)
					std::cout << "[" << getTimeISO8601(true) << "] Alarm Recieved" << std::endl;
				MonitorLoggedData(LogFileTime * 2);
				WriteAllSVG(GoveeMRTGLogs);
				WriteAllSVG(RuuviMRTGLogs);
			}
		}
		std::signal(SIGALRM, previousAlarmHandler);	// Restore original Alarm signal handler
		std::signal(SIGHUP, previousHandlerSIGHUP);	// Restore original Hangup signal handler
		std::signal(SIGINT, previousHandlerSIGINT);	// Restore original Ctrl-C signal handler
	}
	///////////////////////////////////////////////////////////////////////////////////////////////
	std::cerr << ProgramVersionString << " (exiting)" << std::endl;
	return(ExitValue);
}
