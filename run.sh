#!/bin/bash
# Run: ./run.sh ./bin/run_exectime [large/l3]
BIN_FILE=$1
DATASET=$2

MTX_PATH="/home/thor/hdd/benchmarks"
OUTPUT=${DATASET}.output

if [[ "$DATASET" == "large" ]]; then
  mtx=(Belcastro/human_gene1/human_gene1.mtx Janna/Transport/Transport.mtx Belcastro/human_gene2/human_gene2.mtx Schenk_AFE/af_shell8/af_shell8.mtx TSOPF/TSOPF_RS_b2383/TSOPF_RS_b2383.mtx)
elif [[ $DATASET == "l3" ]]; then
  mtx=( Norris/heart1/heart1.mtx Nemeth/nemeth22/nemeth22.mtx Williams/mac_econ_fwd500/mac_econ_fwd500.mtx PARSEC/SiO/SiO.mtx Simon/raefsky4/raefsky4.mtx)
else
  echo "Wrong dataset"
  exit 1
fi


touch $OUTPUT
for m in ${mtx[@]}; do
  f="$MTX_PATH/$m"
  cmd="$BIN_FILE $f csr"

  echo "Running $cmd"
  o=`$cmd`

  echo "$BIN_FILE,$f,$o" >> $OUTPUT
done

