#!/bin/bash
# Camera Node API Test Script

GREEN='\033[0;32m'
YELLOW='\033[0;33m'
RED='\033[0;31m'
NC='\033[0m'

API_URL="http://localhost:8080"

echo -e "${GREEN}Camera Node API Test${NC}"
echo ""

# Test 1: Check ready
echo -e "${YELLOW}Test 1: GET /ready${NC}"
RESPONSE=$(curl -s $API_URL/ready)
echo $RESPONSE | jq '.'
if echo $RESPONSE | jq -e '.ready' > /dev/null; then
    echo -e "${GREEN}✓ Pass${NC}"
else
    echo -e "${RED}✗ Fail${NC}"
fi
echo ""

# Test 2: Get status
echo -e "${YELLOW}Test 2: GET /status${NC}"
RESPONSE=$(curl -s $API_URL/status)
echo $RESPONSE | jq '.'
if echo $RESPONSE | jq -e '.state' > /dev/null; then
    echo -e "${GREEN}✓ Pass${NC}"
else
    echo -e "${RED}✗ Fail${NC}"
fi
echo ""

# Test 3: List recordings
echo -e "${YELLOW}Test 3: GET /recordings${NC}"
RESPONSE=$(curl -s $API_URL/recordings)
echo $RESPONSE | jq '.'
if echo $RESPONSE | jq -e '.count' > /dev/null; then
    echo -e "${GREEN}✓ Pass${NC}"
else
    echo -e "${RED}✗ Fail${NC}"
fi
echo ""

# Test 4: Start recording
echo -e "${YELLOW}Test 4: POST /start${NC}"
RESPONSE=$(curl -s -X POST $API_URL/start)
echo $RESPONSE | jq '.'
if echo $RESPONSE | jq -e '.session_id' > /dev/null; then
    SESSION_ID=$(echo $RESPONSE | jq -r '.session_id')
    echo -e "${GREEN}✓ Pass - Session: $SESSION_ID${NC}"
    
    # Wait 5 seconds
    echo "Recording for 5 seconds..."
    /bin/sleep 5
    
    # Test 5: Stop recording
    echo -e "${YELLOW}Test 5: POST /stop${NC}"
    RESPONSE=$(curl -s -X POST $API_URL/stop)
    echo $RESPONSE | jq '.'
    if echo $RESPONSE | jq -e '.status' > /dev/null; then
        echo -e "${GREEN}✓ Pass${NC}"
    else
        echo -e "${RED}✗ Fail${NC}"
    fi
else
    echo -e "${RED}✗ Fail${NC}"
fi
echo ""

# Test 6: Schedule recording
# Wait for processing to finish
echo "Waiting for conversion to finish..."
while true; do
    STATE=$(curl -s $API_URL/status | jq -r '.state')
    if [ "$STATE" == "idle" ]; then
        break
    fi
    echo -n "."
    sleep 1
done
echo ""

echo -e "${YELLOW}Test 6: POST /start (scheduled)${NC}"
FUTURE=$(date -d '+1 minute' +%s)
RESPONSE=$(curl -s -X POST "$API_URL/start?scheduled=$FUTURE")
echo $RESPONSE | jq '.'
if echo $RESPONSE | jq -e '.status' > /dev/null; then
    echo -e "${GREEN}✓ Pass${NC}"
    
    # Test 7: Cancel scheduled
    echo -e "${YELLOW}Test 7: DELETE /scheduled${NC}"
    RESPONSE=$(curl -s -X DELETE $API_URL/scheduled)
    echo $RESPONSE | jq '.'
    if echo $RESPONSE | jq -e '.status' > /dev/null; then
        echo -e "${GREEN}✓ Pass${NC}"
    else
        echo -e "${RED}✗ Fail${NC}"
    fi
else
    echo -e "${RED}✗ Fail${NC}"
fi
echo ""

echo -e "${GREEN}Tests complete${NC}"

