# Hex String Decoder: 2C5A6M2E5L6L2I0A
$hexString = "2C5A6M2E5L6L2I0A"

# Convert hex chars to bytes, skip non-hex
$bytes = @()
for($i = 0; $i -lt $hexString.Length; $i += 2) {
    $char1 = $hexString[$i]
    $char2 = if($i+1 -lt $hexString.Length) { $hexString[$i+1] } else { '0' }
    
    if($char1 -match '[0-9A-F]' -and $char2 -match '[0-9A-F]') {
        $bytes += [Convert]::ToByte("$char1$char2", 16)
    }
}

# Output arrays
$hexArray = $bytes | ForEach-Object { "0x{0:X2}" -f $_ }

Write-Output "C Array:"
Write-Output "unsigned char data[] = { $($hexArray -join ', ') };"

Write-Output "`nASM:"
Write-Output "data: db $($hexArray -join ', ')"

Write-Output "`nBytes: $($bytes -join ' ')"