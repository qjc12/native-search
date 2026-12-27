param([string]$Root=(Split-Path $PSScriptRoot),[switch]$SkipDictionary)
$ErrorActionPreference='Stop'
$d=Join-Path $Root '离线翻译';New-Item -ItemType Directory -Force -Path $d|Out-Null
function Run-Python([string[]]$Arguments){& $python @Arguments;if($LASTEXITCODE){throw "Python step failed: $($Arguments[0])"}}
if(!(Test-Path -LiteralPath "$d\runtime\Scripts\python.exe")){
 py -3.12 -m venv "$d\runtime";if($LASTEXITCODE){throw 'Install Python 3.12 x64 first'}
}
$python="$d\runtime\Scripts\python.exe"
Run-Python @('-m','pip','install','--disable-pip-version-check','ctranslate2==4.9.5','sentencepiece==0.2.3','numpy==2.5.5','pyyaml==6.0.5')
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'translate.py') -Destination $d -Force
$hash=@{en_zh='433E7C4F034D87FBE2353161E05F18646D7999452F801A4E1F0378522B9850AB';zh_en='62E7AF5A3A48B530E47B7B3E5C78C2DE79073ECD815750D2BF3AB35B4A67DA2D'}
foreach($pair in @('en_zh','zh_en')){
 $model=Join-Path $d "translate-$pair-1_9"
 if((Test-Path -LiteralPath "$model\model\model.bin") -and (Test-Path -LiteralPath "$model\sentencepiece.model")){continue}
 $archive=Join-Path $d "$pair.argosmodel"
 if(!(Test-Path -LiteralPath $archive)){curl.exe -fL --retry 2 --max-time 240 "https://argos-net.com/v1/translate-$pair-1_9.argosmodel" -o $archive;if($LASTEXITCODE){throw "Model download failed: $pair"}}
 if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $hash[$pair]){throw "Model SHA256 mismatch: $pair"}
 Run-Python @('-c','import zipfile,sys; z=zipfile.ZipFile(sys.argv[1]); z.extractall(sys.argv[2],[n for n in z.namelist() if "/stanza/" not in n])',$archive,$d)
}
if(!$SkipDictionary -and (!(Test-Path "$d\offline_words.tsv.gz") -or !(Test-Path "$d\reverse_words.tsv.gz") -or !(Test-Path "$d\word_details.tsv.gz"))){
 $csv=Join-Path $d 'ecdict.csv';$baseline=Join-Path $d 'dictionary-baseline';New-Item -ItemType Directory -Force -Path $baseline|Out-Null
 if(!(Test-Path -LiteralPath $csv)){curl.exe -fL --retry 2 --max-time 300 'https://raw.githubusercontent.com/skywind3000/ECDICT/39cfb9672c0906b63569e0453c2e6abfb9ab182a/ecdict.csv' -o $csv;if($LASTEXITCODE){throw 'ECDICT download failed'}}
 if((Get-FileHash -LiteralPath $csv -Algorithm SHA256).Hash -ne 'd1ecbdf9ee2b920afb6f430ca6b6bb9f559588cf0dff86e04bd255f9390843cc'){throw 'ECDICT SHA256 mismatch'}
 $tools=Join-Path $PSScriptRoot 'dictionary'
 Run-Python @("$tools\build_offline_dictionary.py",$csv,"$baseline\offline_words.tsv.gz")
 Run-Python @("$tools\build_reverse_dictionary.py","$baseline\offline_words.tsv.gz","$baseline\reverse_words.tsv.gz",'--ecdict-csv',$csv)
 Run-Python @("$tools\build_dictionary_details.py","$baseline\offline_words.tsv.gz",$csv,"$baseline\word_details.tsv.gz")
 Run-Python @("$tools\build_expanded_dictionary.py",$csv,$baseline,$d)
}
if(!$SkipDictionary -and (Test-Path "$d\offline_words.tsv.gz") -and (Test-Path "$d\reverse_words.tsv.gz") -and (Test-Path "$d\word_details.tsv.gz")){Run-Python @((Join-Path $PSScriptRoot 'dictionary\build_native_index.py'),$d)}
foreach($n in @('ECDICT-LICENSE.txt','ECDICT-DETAILS-NOTICE.md')){$p=Join-Path (Join-Path $PSScriptRoot 'dictionary') $n;if(Test-Path -LiteralPath $p){Copy-Item -LiteralPath $p -Destination $d -Force}}
Write-Host 'Offline translation is ready.'
