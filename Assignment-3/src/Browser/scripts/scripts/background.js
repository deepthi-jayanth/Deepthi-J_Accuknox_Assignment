let websocket;
let text;
let pingInterval;

chrome.runtime.onMessage.addListener((message, sender, sendResponse) => {
  if (message.type === "WEBSOCKET") {
    console.log("Chrome runtime started");

    if (websocket && websocket.readyState === WebSocket.OPEN) {
      console.log("WebSocket already open, sending message");
      websocket.send(message.data);
      sendResponse({ success: true, data: "Message sent" });
    } else {
      const wsUri = "ws://127.0.0.1:5432";
      websocket = new WebSocket(wsUri);

      websocket.onopen = (e) => {
        console.log("WebSocket opened");
        websocket.send(message.data);
        sendResponse({ success: true, data: "Message sent" });

        // Start pinging every 5 seconds
        pingInterval = setInterval(() => {
          websocket.send("ping");
          console.log("Sent: ping");
        }, 5000);
      };

      websocket.onerror = (error) => {
        console.error("WebSocket error:", error);
        sendResponse({ success: false, error: "WebSocket error" });
      };

      websocket.onmessage = (e) => {
        console.log("WebSocket message from server: ", e.data);

        if (e.data === "pong") {
          console.log("Received: pong");
        } else {
          sendResponse({ success: true, data: "Message Received" });
          text = e.data;
        }
      };

      websocket.onclose = (e) => {
        console.log("WebSocket closed");
        clearInterval(pingInterval);
      };
    }

    return true;
  }

  if (message.type === "GET_TEXT") {
    sendResponse({ success: true, data: text });
  }
});
