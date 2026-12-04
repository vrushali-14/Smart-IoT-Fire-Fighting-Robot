
import { initializeApp } from
"https://www.gstatic.com/firebasejs/12.0.0/firebase-app.js";

import {
    getAuth,
    signInWithEmailAndPassword
} from
"https://www.gstatic.com/firebasejs/12.0.0/firebase-auth.js";

const firebaseConfig = {
  apiKey: "AIzaSyAEXGnTjblB4gsLR-AJZMekQwvec7xRSEg",
  authDomain: "smart-fire-robot-ba48b.firebaseapp.com",
  databaseURL: "https://smart-fire-robot-ba48b-default-rtdb.asia-southeast1.firebasedatabase.app",
  projectId: "smart-fire-robot-ba48b",
  storageBucket: "smart-fire-robot-ba48b.firebasestorage.app",
  messagingSenderId: "721044099905",
  appId: "1:721044099905:web:158aff2787e108e5e607c0"
};

const app = initializeApp(firebaseConfig);
const auth = getAuth(app);

const form = document.getElementById("loginForm");
const message = document.getElementById("loginMessage");
const button = document.getElementById("loginButton");

form.addEventListener("submit", async (event) => {
    event.preventDefault();

    const email = document.getElementById("email").value.trim();
    const password = document.getElementById("password").value;

    button.disabled = true;
    message.textContent = "Signing in...";

    try {
        await signInWithEmailAndPassword(auth, email, password);

        message.textContent = "Login successful. Opening dashboard...";

        window.location.href = "controller.html";

    } catch (error) {
        console.error(error.code);

        message.textContent =
            "Login failed. Check your email, password and Firebase setup.";

        button.disabled = false;
    }
});
