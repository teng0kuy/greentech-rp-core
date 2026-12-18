while($true){
  $p = Get-Process greentech -ErrorAction SilentlyContinue
  if($p){ try { $p.PriorityClass='High'; Add-Content C:\boost1.log ("SET " + (Get-Date).ToString('HH:mm:ss.fff') + " " + $p.PriorityClass) } catch {}; break }
  Start-Sleep -Milliseconds 300
}
