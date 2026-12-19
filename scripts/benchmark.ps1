# Runs the three programs on different images, kernel sizes and numbers of
# threads/processes (3 times each) and saves the times in results.csv.
# Run from the LowPassFilter folder:
#   powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1

$images  = "lena.png", "test.png", "large_4k.png", "large_8k.png"
$kernels = 3, 9, 15
$workers = 1, 2, 4, 6, 8, 12, 16, 20
$repeats = 3
$mpiexec = "C:\Program Files\Microsoft MPI\Bin\mpiexec.exe"
$out = "Data/Output/benchmark.png"

"version,image,k,workers,time_ms" | Set-Content results.csv

# returns the number from the program's "Time: ... ms" line
function Get-Time($output) {
    $line = $output | Where-Object { $_ -like "Time:*" }
    return $line.Split(" ")[1]
}

foreach ($img in $images) {
    foreach ($k in $kernels) {
        Write-Host "$img  k=$k"
        for ($i = 0; $i -lt $repeats; $i++) {
            $t = Get-Time (& .\bin\sequential.exe Data/Input/$img $out $k)
            "sequential,$img,$k,1,$t" | Add-Content results.csv

            foreach ($n in $workers) {
                $t = Get-Time (& .\bin\openmp.exe Data/Input/$img $out $k $n)
                "openmp,$img,$k,$n,$t" | Add-Content results.csv

                $t = Get-Time (& $mpiexec -n $n .\bin\mpi.exe Data/Input/$img $out $k)
                "mpi,$img,$k,$n,$t" | Add-Content results.csv
            }
        }
    }
}
Write-Host "Saved results.csv"
