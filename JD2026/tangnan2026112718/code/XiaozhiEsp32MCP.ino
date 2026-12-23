/*
 * XiaozhiEsp32MCP.ino —— 期末项目小组工程（节选）
 *
 * 来源：三张 Arduino IDE 代码截图（XiaozhiEsp32MCP.ino / XiaozhiEsp32MCP(1).ino）
 * 说明：只转录截图中可见的部分，顺序按截图的原始行号排列。
 *      被截图右侧截断的行，仅补全了 JSON 结构上明显缺失的收尾，
 *      并在该行下方用「截断补齐」标注；其余内容未做任何改写。
 *      因此本文件是节选，不保证能直接编译。
 */

// ============================================================
// 片段一：setup() 尾部与 loop()          （截图行号 45—88）
// ============================================================

  DEBUG_SERIAL.println("\n\n[ESP32 MCP客户端] 初始化...");

  // 初始化LED
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // 连接WiFi
  setupWiFi();

  // 初始化MCP客户端
  if (mcpClient.begin(MCP_ENDPOINT, onMcpConnectionChange)) {
    DEBUG_SERIAL.println("[ESP32 MCP客户端] 初始化成功，尝试连接到MCP服务器...");
  } else {
    DEBUG_SERIAL.println("[ESP32 MCP客户端] 初始化失败！");
  }

  // 显示帮助信息
  DEBUG_SERIAL.println("\n使用说明:");
  DEBUG_SERIAL.println("- 通过串口控制台输入命令并回车发送");
  DEBUG_SERIAL.println("- 从MCP服务器接收的消息将显示在串口控制台上");
  DEBUG_SERIAL.println("- 输入\"help\"查看可用命令");
  DEBUG_SERIAL.println();
}

void loop() {
  // 处理MCP客户端
  mcpClient.loop();

  // 处理来自串口的命令
  processSerialCommands();

  // 状态LED显示
  if (!wifiConnected) {
    // WiFi未连接：快速闪烁
    blinkLed(1, 100);
  } else if (!mcpConnected) {
    // WiFi已连接但MCP未连接：慢闪
    blinkLed(1, 500);
  } else {
    // 全部连接成功：LED亮起
    digitalWrite(LED_PIN, HIGH);
  }
}

// ============================================================
// 片段二：registerMcpTools() 中的 LED 控制工具
// ============================================================

void registerMcpTools() {
  DEBUG_SERIAL.println("[MCP] 注册工具...");

  // 注册LED控制工具
  mcpClient.registerTool(
    "led_blink",                                                    // 工具名称
    "控制ESP32 LED状态",                                             // 工具描述
    "{\"properties\":{\"state\":{\"title\":\"LED状态\",\"type\":\"string\",\"enum\":[\"on\",\"off\",\"Blink\"]}},\"required\":[\"state\"],\"title\":\"LedControlArguments\",\"type\":\"object\"}",
    // 上一行末尾 \"type\":\"object\"} 属截断补齐
    [](const String& args) {
      // 解析参数
      DEBUG_SERIAL.println("[工具] LED控制: " + args);
      DynamicJsonDocument doc(256);
      DeserializationError error = deserializeJson(doc, args);

      if (error) {
        // 返回错误响应
        WebSocketMCP::ToolResponse response("{\"success\":false,\"error\":\"无效的参数格式\"}", true);
        return response;
      }

      String state = doc["state"].as<String>();
      DEBUG_SERIAL.println("[工具] LED控制: " + state);

      // 控制LED
      if (state == "on") {
        digitalWrite(LED_PIN, HIGH);
      } else if (state == "off") {
        digitalWrite(LED_PIN, LOW);
      } else if (state == "Blink") {
        // 这里可以进入闪烁模式
        // 为简单起见，我们只切换几次LED状态
        for (int i = 0; i < 5; i++) {
          digitalWrite(LED_PIN, HIGH);
          delay(200);
          digitalWrite(LED_PIN, LOW);
          delay(200);
        }
      }

      // 返回成功响应
      String resultJson = "{\"success\":true,\"state\":\"" + state + "\"}";
      return WebSocketMCP::ToolResponse(resultJson);
    }
  );
}

// ============================================================
// 片段三：系统信息工具与计算器工具
// ============================================================

      int32_t freeHeap = ESP.getFreeHeap() / 1024;

      // 构造JSON响应
      String resultJson = "{\"success\":true,\"model\":\"" + chipModel + "\",\"chipId\":\"" + String(chipId, HEX) +
                          "\",\"flashSize\":" + String(flashSize) + ",\"freeHeap\":" + String(freeHeap) +
                          ",\"wifiStatus\":\"" + (WiFi.status() == WL_CONNECTED ? "connected" : "disconnected") +
                          "\",\"ipAddress\":\"" + WiFi.localIP().toString() + "\"}";

      return WebSocketMCP::ToolResponse(resultJson);
    }
  );
  DEBUG_SERIAL.println("[MCP] 系统信息工具已注册");

  // 注册计算器工具（简单示例）
  mcpClient.registerTool(
    "calculator",
    "简单计算器",
    "{\"properties\":{\"expression\":{\"title\":\"表达式\",\"type\":\"string\"}},\"required\":[\"expression\"],\"title\":\"CalculatorArguments\",\"type\":\"object\"}",
    // 上一行末尾 \"type\":\"object\"} 属截断补齐
    [](const String& args) {
      DEBUG_SERIAL.println("[简单计算器]：" + args);
      DynamicJsonDocument doc(256);
      deserializeJson(doc, args);

      String expr = doc["expression"].as<String>();
      DEBUG_SERIAL.println("[工具] 计算器: " + expr);

      // 这里只是演示，实际应用中需要实现表达式计算
      // 我们只处理简单的加减法
      int result = 0;
      if (expr.indexOf("+") > 0) {
        int plusPos = expr.indexOf("+");
        int a = expr.substring(0, plusPos).toInt();
        int b = expr.substring(plusPos + 1).toInt();
        result = a + b;
      } else if (expr.indexOf("-") > 0) {
        int minusPos = expr.indexOf("-");
        int a = expr.substring(0, minusPos).toInt();
        int b = expr.substring(minusPos + 1).toInt();
        result = a - b;
      }

      String resultJson = "{\"success\":true,\"expression\":\"" + expr + "\",\"result\":" + String(result) + "}";
      return WebSocketMCP::ToolResponse(resultJson);
    }
  );
}