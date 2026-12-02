{
  pkgs,
  lawnch-module-api,
  root,
}:

name:

let
  lib = pkgs.lib;
  modDir = root + "/modules/${name}";
  commonDir = root + "/common";
  depsFile = modDir + "/deps.nix";

  parseCMakeVersion =
    file:
    let
      content = builtins.readFile file;
      m = builtins.match ".*project\\([^)]*VERSION[[:space:]]+([0-9]+\\.[0-9]+\\.[0-9]+).*" content;
    in
    if m != null then builtins.head m else "0.1.0";

  extraDeps = if builtins.pathExists depsFile then import depsFile { inherit pkgs; } else [ ];
in
pkgs.stdenv.mkDerivation {
  pname = "lawnch-module-${name}";
  version = parseCMakeVersion (modDir + "/CMakeLists.txt");

  src = lib.fileset.toSource {
    inherit root;
    fileset = lib.fileset.unions [
      commonDir
      modDir
    ];
  };
  sourceRoot = "source/modules/${name}";

  nativeBuildInputs = [
    pkgs.cmake
  ]
  ++ lib.optional (name == "emoji") pkgs.python3;

  buildInputs = [
    lawnch-module-api
  ]
  ++ extraDeps;

  cmakeFlags = [
    "-DCMAKE_BUILD_TYPE=Release"
    "-DLawnchModuleApi_DIR=${lawnch-module-api}/lib/cmake/LawnchModuleApi"
  ];

  enableParallelBuilding = true;

  installPhase = ''
    runHook preInstall
    mkdir -p $out/lib
    cp lib/liblawnch-${name}.so $out/lib/
    runHook postInstall
  '';

  meta = with lib; {
    description = "Lawnch search module (${name})";
    homepage = "https://github.com/hoppxi/lawnch-modules";
    license = licenses.mit;
    platforms = platforms.linux;
  };
}
