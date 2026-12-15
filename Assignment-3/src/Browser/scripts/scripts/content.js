// Get the currently selected text from an active element or the document
function getSelectedText() {
  let selectedText = "";
  const activeElement = document.activeElement;

  if (activeElement && (activeElement.tagName === "INPUT" || activeElement.tagName === "TEXTAREA")) {
    const inputTypes = ["text", "password", "email", "search", "tel", "url", "textarea"];
    if (inputTypes.includes(activeElement.type)) {
      selectedText = activeElement.value.substring(
        activeElement.selectionStart,
        activeElement.selectionEnd
      );
    }
  } else if (window.getSelection) {
    selectedText = window.getSelection().toString();
  } else if (document.selection && document.selection.type !== "Control") {
    selectedText = document.selection.createRange().text;
  }

  return selectedText;
}

// Paste data into the currently focused element or update its content
function pasteData(data) {
  const element = document.activeElement;
  if (element && (element.tagName === "INPUT" || element.tagName === "TEXTAREA")) {
    element.value = data;
  } else if (element) {
    element.innerHTML = data;
  }
}

// Fetch text from the background script
function getTextFromBackground() {
  chrome.runtime.sendMessage({ type: "GET_TEXT" }, (response) => {
    if (response.success) {
      pasteData(response.data);
    } else {
      console.error("Error fetching text:", response.error);
    }
  });
}

// Send a message to the background script for WebSocket operations
function callWebSocket(message) {
  chrome.runtime.sendMessage({ type: "WEBSOCKET", data: message }, (response) => {
    if (!response.success) {
      console.error("WebSocket error:", response.error);
    }
  });
}

// Prevent default form submission on page load
window.addEventListener("load", () => {
  const form = document.querySelector("form");
  if (form) {
    form.addEventListener("submit", (event) => event.preventDefault());
  }
});

// Hotkey listener for Ctrl+Shift+Z ||| PASTE event
document.addEventListener("keydown", (event) => {
  if (event.ctrlKey && event.shiftKey && event.key === "Z") {
    event.preventDefault();
    getTextFromBackground();
  }
});

// Hotkey listener for Ctrl+Shift+S ||| COPY event
document.addEventListener("keydown", (event) => {
  if (event.ctrlKey && event.shiftKey && event.key === "S") {
    event.preventDefault();
    const selectedText = getSelectedText();
    callWebSocket(selectedText);
  }
});
