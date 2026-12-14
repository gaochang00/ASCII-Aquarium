import fs from "node:fs";
import assert from "node:assert/strict";
import { chromium } from "playwright";

const header = fs.readFileSync("ASCII_Aquarium_CYD/WebControl.h", "utf8");
const match = header.match(/const char AQUARIUM_WEB_CONTROL_HTML\[\] PROGMEM = R"HTML\(([\s\S]*?)\)HTML";/);
assert.ok(match, "embedded web dashboard HTML must be present");
const html = match[1];

const browser = await chromium.launch({ headless: true });
const page = await browser.newPage();
const controls = [];
const actions = [];

page.on("pageerror", error => { throw error; });

await page.route("**/api/status?*", async route => {
  await route.fulfill({
    status: 200,
    contentType: "application/json",
    body: JSON.stringify({
      connected: true, ip: "192.168.1.108", rssi: -48,
      fish: 18, bubbles: 12, autoFeed: 2, octopus: 12, seahorse: 2,
      snail: 2, jellyfish: 1, background: 1, bgRainbow: true, autoSky: true,
      bgColor: "#003B78", sway: 1.1, length: 1.35, randomness: 0.35,
      clockVisible: true, clock24: true, clockStyle: 0, timezone: 22,
      lcd: 85, ambientEnabled: true, ambient: 45, ambientColor: "#00AACC",
      ambientRainbow: false, lightSchedule: true, frameId: 42
    })
  });
});
await page.route("**/api/control", async route => {
  controls.push(new URLSearchParams(route.request().postData() || ""));
  await route.fulfill({ status: 200, contentType: "application/json", body: '{"ok":true}' });
});
await page.route("**/api/action?*", async route => {
  actions.push(new URL(route.request().url()).searchParams.get("action"));
  await route.fulfill({ status: 200, contentType: "application/json", body: '{"ok":true}' });
});
await page.route("**/api/frame?*", async route => {
  await route.fulfill({
    status: 200,
    headers: { "Content-Type": "application/octet-stream", "X-Frame-Id": "42" },
    body: Buffer.alloc(160 * 120 * 2, 0x1f)
  });
});

await page.route("http://aquarium.local/", route => route.fulfill({ status: 200, contentType: "text/html", body: html }));
await page.goto("http://aquarium.local/", { waitUntil: "domcontentloaded" });
await page.waitForFunction(() => document.querySelector("#connection")?.textContent === "ONLINE");
await page.waitForFunction(() => document.querySelector("#frameInfo")?.textContent.includes("frame 42"));

assert.equal(await page.locator("#fish").inputValue(), "18", "status should populate fish slider");
assert.equal(await page.locator("#autoSky").isChecked(), true, "checkbox status must sync using checked state");
assert.equal(await page.locator("#bgRainbow").isChecked(), true, "rainbow checkbox must sync");
assert.equal(await page.locator("#clockVisible").isChecked(), true, "clock checkbox must sync");
assert.equal(await page.locator("#ambientEnabled").isChecked(), true, "ambient checkbox must sync");
assert.equal(await page.locator("#lightSchedule").isChecked(), true, "schedule checkbox must sync");

await page.locator("#fish").evaluate(el => {
  el.value = "20";
  el.dispatchEvent(new Event("input", { bubbles: true }));
  el.dispatchEvent(new Event("change", { bubbles: true }));
});
await page.waitForFunction(() => document.querySelector("#fishValue")?.textContent === "20");
await page.waitForFunction(() => document.querySelector("#fish").value === "20");
await page.locator("#autoFeed").selectOption("4");
await page.locator("#octopus").selectOption("4");
await page.locator("#seahorse").selectOption("6");
await page.locator("#snail").selectOption("0");
await page.locator("#jellyfish").selectOption("2");
await page.locator("#background").selectOption("3");
await page.locator("#clockStyle").selectOption("1");
await page.locator("#timezone").selectOption("23");
await page.locator("#ambientRainbow").selectOption("1");
await page.locator("#bgRainbow").uncheck();
await page.locator("#autoSky").uncheck();
await page.locator("#clockVisible").uncheck();
await page.locator("#ambientEnabled").uncheck();
await page.locator("#lightSchedule").uncheck();
await page.locator("#sway").evaluate(el => {
  el.value = "1.5";
  el.dispatchEvent(new Event("input", { bubbles: true }));
  el.dispatchEvent(new Event("change", { bubbles: true }));
});
await page.locator("#length").evaluate(el => {
  el.value = "1.2";
  el.dispatchEvent(new Event("input", { bubbles: true }));
  el.dispatchEvent(new Event("change", { bubbles: true }));
});
await page.locator("#randomness").evaluate(el => {
  el.value = "0.2";
  el.dispatchEvent(new Event("input", { bubbles: true }));
  el.dispatchEvent(new Event("change", { bubbles: true }));
});
await page.locator("#ambient").evaluate(el => {
  el.value = "60";
  el.dispatchEvent(new Event("input", { bubbles: true }));
  el.dispatchEvent(new Event("change", { bubbles: true }));
});
await page.locator("#lcd").evaluate(el => {
  el.value = "70";
  el.dispatchEvent(new Event("input", { bubbles: true }));
  el.dispatchEvent(new Event("change", { bubbles: true }));
});
await page.locator("#bgColor").evaluate(el => {
  el.value = "#112233";
  el.dispatchEvent(new Event("change", { bubbles: true }));
});
await page.locator("#ambientColor").evaluate(el => {
  el.value = "#22AA77";
  el.dispatchEvent(new Event("change", { bubbles: true }));
});
await page.locator("#feed").click();
await page.locator("#respawn").click();
await page.waitForTimeout(200);

assert.ok(controls.some(body => body.get("fish") === "20"), "fish slider should POST updated value");
assert.ok(controls.some(body => body.get("autoFeed") === "4"), "automatic feeding should POST");
assert.ok(controls.some(body => body.get("octopus") === "4"), "octopus frequency should POST");
assert.ok(controls.some(body => body.get("seahorse") === "6"), "seahorse frequency should POST");
assert.ok(controls.some(body => body.get("snail") === "0"), "snail frequency should POST");
assert.ok(controls.some(body => body.get("jellyfish") === "2"), "jellyfish frequency should POST");
assert.ok(controls.some(body => body.get("background") === "3"), "background style should POST");
assert.ok(controls.some(body => body.get("sway") === "1.5"), "seaweed sway should POST");
assert.ok(controls.some(body => body.get("length") === "1.2"), "seaweed length should POST");
assert.ok(controls.some(body => body.get("randomness") === "0.2"), "seaweed randomness should POST");
assert.ok(controls.some(body => body.get("ambient") === "60"), "ambient brightness should POST");
assert.ok(controls.some(body => body.get("clockStyle") === "1"), "clock style should POST");
assert.ok(controls.some(body => body.get("timezone") === "23"), "timezone should POST");
assert.ok(controls.some(body => body.get("ambientRainbow") === "1"), "ambient rainbow should POST");
assert.ok(controls.some(body => body.get("bgRainbow") === "0"), "background rainbow toggle should POST");
assert.ok(controls.some(body => body.get("autoSky") === "0"), "Auto Sky toggle should POST");
assert.ok(controls.some(body => body.get("clockVisible") === "0"), "clock visibility should POST");
assert.ok(controls.some(body => body.get("ambientEnabled") === "0"), "ambient light toggle should POST");
assert.ok(controls.some(body => body.get("lightSchedule") === "0"), "light schedule toggle should POST");
assert.ok(controls.some(body => body.get("lcd") === "70"), "LCD brightness should POST");
assert.ok(controls.some(body => body.get("bgColor") === "#112233"), "background colour should POST");
assert.ok(controls.some(body => body.get("ambientColor") === "#22AA77"), "ambient colour should POST");
assert.ok(actions.includes("feed"), "feed action should call feed endpoint");
assert.ok(actions.includes("respawn"), "respawn action should call respawn endpoint");
assert.equal(await page.locator("#deviceIp").textContent(), "Device IP: 192.168.1.108");
assert.equal(await page.locator("#rssi").textContent(), "Wi-Fi: -48 dBm");

console.log("PASS: dashboard loads, device state syncs, checkbox state syncs, preview frame renders, fish control POSTs, feed and respawn actions POST.");
await browser.close();
