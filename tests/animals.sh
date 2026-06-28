cat > tests/animals.sh << 'EOF'
echo cat
echo dog | tr o 0
echo horse > h.txt
cat < h.txt
echo bear wolf lion | wc -w
ls | grep '\.h$'
and echo bird
or echo fish
EOF
