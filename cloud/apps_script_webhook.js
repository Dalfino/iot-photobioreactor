/**
 * Google Apps Script webhook — appends one row per device reading to a
 * Google Sheet (long-term structured storage alongside the live Blynk view).
 *
 * Provenance: reconstructed from Appendix B of the FYP report
 * "IoT-Based Photobioreactor" (UniKL MIIT, March 2025).
 *
 * Deploy as a Web App (execute as me, accessible to anyone with the link),
 * then put the deployment URL into the firmware's googleScriptURL constant.
 */

function doGet(e) {
  console.log("Received GET request:", JSON.stringify(e));
  return handleResponse(e);
}

function handleResponse(e) {
  try {
    // Active spreadsheet and target sheet
    var spreadsheet = SpreadsheetApp.getActiveSpreadsheet();
    var sheet = spreadsheet.getSheetByName("Sheet1") || spreadsheet.getActiveSheet();

    console.log("Received parameters:", JSON.stringify(e.parameters));

    // One row per device reading
    var rowData = [
      new Date(),
      e.parameters.light || "",    // LDR dark state (1/0)
      e.parameters.co2 || "",      // CO2 ppm
      e.parameters.temp || "",     // temperature (degC)
      e.parameters.humidity || "", // humidity (%)
      e.parameters.lights || "",   // LED state (ON/OFF)
      e.parameters.fan || ""       // fan state (ON/OFF)
    ];
    sheet.appendRow(rowData);

    return ContentService.createTextOutput(
      JSON.stringify({ status: "success", data: rowData })
    ).setMimeType(ContentService.MimeType.JSON);
  } catch (error) {
    return ContentService.createTextOutput(
      JSON.stringify({ status: "error", message: error.toString() })
    ).setMimeType(ContentService.MimeType.JSON);
  }
}
