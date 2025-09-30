import streamlit as st
import requests
import pandas as pd
import time

CHANNEL_ID = "SEU_CHANNEL_ID"
READ_API_KEY = "SUA_API_KEY_DE_LEITURA"
URL = f"https://api.thingspeak.com/channels/{CHANNEL_ID}/feeds.json?api_key={READ_API_KEY}&results=20"

def get_data():
    try:
        response = requests.get(URL)
        data = response.json()
        feeds = data["feeds"]
        df = pd.DataFrame(feeds)
        df["created_at"] = pd.to_datetime(df["created_at"])
        df["temperature"] = pd.to_numeric(df["field1"])
        df["humidity"] = pd.to_numeric(df["field2"])
        df["people"] = pd.to_numeric(df["field3"])
        df["status_led"] = pd.to_numeric(df["field4"])
        return df
    except:
        return pd.DataFrame()

def calcular_temp_ideal(temp, pessoas):
    if pessoas > 10:
        return max(22, temp - 5)
    elif pessoas > 5:
        return max(23, temp - 3)
    else:
        return max(24, temp - 2)

st.set_page_config(page_title="Dashboard Parada BRT", layout="wide")
st.title("Dashboard - Monitoramento da Parada BRT")

placeholder = st.empty()

while True:
    df = get_data()
    if not df.empty:
        with placeholder.container():
            temp = df["temperature"].iloc[-1]
            umi = df["humidity"].iloc[-1]
            pessoas = df["people"].iloc[-1]
            status_led = df["status_led"].iloc[-1]
            temp_ideal = calcular_temp_ideal(temp, pessoas)

            col1, col2, col3, col4 = st.columns(4)
            col1.metric("Temperatura Externa", f"{temp:.1f} °C")
            col2.metric("Umidade", f"{umi:.1f} %")
            col3.metric("Pessoas", f"{pessoas}")
            col4.metric("Temp. Ideal Interna", f"{temp_ideal:.1f} °C")

            if status_led == 1:
                st.error("Ambiente Desconfortável")
            else:
                st.success("Condições Adequadas")

            st.subheader("Histórico de Leituras")
            st.line_chart(df.set_index("created_at")[["temperature", "humidity"]])
            st.bar_chart(df.set_index("created_at")[["people"]])
    else:
        st.warning("Não foi possível obter dados do ThingSpeak.")

    time.sleep(15)
