interface MessagePayload {
    text: string;
}

interface WebSocketMessage {
    type: string;
    payload: MessagePayload;
}

const messagesContainer = document.getElementById('messages') as HTMLElement;
const messageInput = document.getElementById('message-input') as HTMLTextAreaElement;
const sendButton = document.getElementById('send-button') as HTMLButtonElement;

let socket: WebSocket;

/**
 * Appends a new message to the chat window.
 * @param {string} text The message text.
 * @param {'user' | 'bot' | 'system'} sender The sender of the message.
 */
function appendMessage(text: string, sender: 'user' | 'bot' | 'system'): void {
    const messageElement = document.createElement('div');
    messageElement.classList.add('message', `${sender}-message`);

    // For system messages, just add the text.
    if (sender === 'system') {
        const content = document.createElement('div');
        content.classList.add('message-content');
        content.innerText = text;
        messageElement.appendChild(content);
    } else {
        // For user and bot messages, create the avatar and content structure.
        const avatar = document.createElement('div');
        avatar.classList.add('message-avatar');
        avatar.innerText = sender === 'user' ? 'U' : 'A';

        const content = document.createElement('div');
        content.classList.add('message-content');
        content.innerText = text;

        messageElement.appendChild(avatar);
        messageElement.appendChild(content);
    }

    messagesContainer.appendChild(messageElement);
    // Scroll to the bottom
    messagesContainer.scrollTop = messagesContainer.scrollHeight;
}

function connectToWebSocket(): void {
    // Attempt to connect to the WebSocket server
    socket = new WebSocket('ws://127.0.0.1:5000/ws');

    socket.onopen = function(event: Event): void {
        console.log("WebSocket connection established.");
        appendMessage('Connected to the Python backend.', 'system');
    };

    socket.onmessage = function(event: MessageEvent): void {
        console.log('Renderer received:', event.data);
        try {
            const message: WebSocketMessage = JSON.parse(event.data);
            if (message && message.payload && message.payload.text) {
                appendMessage(message.payload.text, 'bot');
            } else {
                // Handle non-JSON or differently structured messages
                appendMessage(event.data, 'bot');
            }
        } catch(e) {
            console.warn("Received non-JSON message from backend:", event.data);
            appendMessage(event.data, 'bot');
        }
    };

    socket.onclose = function(event: CloseEvent): void {
        console.log('WebSocket connection closed.');
        appendMessage('Disconnected from the Python backend. Attempting to reconnect...', 'system');
        // Attempt to reconnect after a delay
        setTimeout(connectToWebSocket, 3000); 
    };

    socket.onerror = function(error: Event): void {
        console.error('WebSocket Error:', error);
        appendMessage('Could not connect to the Python backend.', 'system');
    };
}


function handleSendMessage(): void {
    const messageText = messageInput.value.trim();
    if (messageText && socket && socket.readyState === WebSocket.OPEN) {
        appendMessage(messageText, 'user');
        
        const messagePayload: WebSocketMessage = {
            type: 'chat_message',
            payload: {
                text: messageText
            }
        };
        
        socket.send(JSON.stringify(messagePayload));
        messageInput.value = ''; // Clear input
        autoResizeTextarea(); // Reset height
    } else {
        appendMessage('Cannot send message. Not connected to the backend.', 'system');
        console.log('Cannot send message, WebSocket is not open. State:', socket ? socket.readyState : 'uninitialized');
    }
}

function autoResizeTextarea(): void {
    messageInput.style.height = 'auto'; // Reset height
    messageInput.style.height = `${messageInput.scrollHeight}px`; // Set to content height
}

// --- Event Listeners ---

sendButton.addEventListener('click', handleSendMessage);

messageInput.addEventListener('keydown', (event: KeyboardEvent) => {
    if (event.key === 'Enter' && !event.shiftKey) {
        event.preventDefault(); // Prevent new line on Enter
        handleSendMessage();
    }
});

messageInput.addEventListener('input', autoResizeTextarea);

// Initial connection attempt
window.addEventListener('load', () => {
    connectToWebSocket();
    autoResizeTextarea(); // Initial size check
});
