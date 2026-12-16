#include <WiFi.h>

const char *id  = "YOUR_WIFI_SSID";     // 真实 SSID 未提交到公开仓库
const char *psw = "YOUR_WIFI_PASSWORD"; // 真实密码未提交到公开仓库

String transEncryptionType(wifi_auth_mode_t encryptionType)
{ // 对比出该wifi网络加密类型并返回相应的String值
	switch (encryptionType)
	{
	case (WIFI_AUTH_OPEN):
		return "Open";
	case (WIFI_AUTH_WEP):
		return "WEP";
	case (WIFI_AUTH_WPA_PSK):
		return "WPA_PSK";
	case (WIFI_AUTH_WPA2_PSK):
		return "WPA2_PSK";
	case (WIFI_AUTH_WPA_WPA2_PSK):
		return "WPA_WPA2_PSK";
	case (WIFI_AUTH_WPA2_ENTERPRISE):
		return "WPA2_ENTERPRISE";
	default:
		return ("Unkonwn EncryptionType");
	}
}

void scanNetworks()
{ // 扫描周边wifi网络，并显示wifi数量，打印它们的属性（ssid，信号强度，加密方式，mac地址）
	int numberOfNetworks = WiFi.scanNetworks();
	Serial.print("The number of networks found is:");
	Serial.println(numberOfNetworks);
	for (int i = 0; i < numberOfNetworks; i++)
	{
		Serial.print("Networkname: ");
		Serial.println(WiFi.SSID(i));
		Serial.print("Signalstrength: ");
		Serial.println(WiFi.RSSI(i));
		Serial.print("MACaddress: ");
		Serial.println(WiFi.BSSIDstr(i));
		Serial.print("Encryptiontype: ");
		String encryptionTypeDescription = transEncryptionType(WiFi.encryptionType(i));
		Serial.println(encryptionTypeDescription);
		Serial.println("-----------------------");
	}
}

void connect()
{ // 连接到指定wifi
	WiFi.disconnect();
	WiFi.begin(id, psw);
	WiFi.setTxPower(WIFI_POWER_5dBm);
	while (WiFi.status() != WL_CONNECTED)
	{
		delay(1000);
		Serial.println("正在尝试连接该wifi...");
	}
	Serial.println("连接成功！");
}

void setup()
{
	Serial.begin(115200);			   // 初始化配置，波特率115200
	scanNetworks();					   // 扫描wifi并打印信息
	connect();						   // 连接到指定wifi
	Serial.println(WiFi.macAddress()); // 打印esp32的mac地址
	Serial.println(WiFi.localIP());	   // esp32此刻的本地ip地址
	WiFi.disconnect(true);			   // 断开当前wifi网络的连接
	Serial.println(WiFi.localIP());	   // 打印esp32此刻的本地ip地址
}

void loop()
{

}